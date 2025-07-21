#include "PythonProcessManager.h"
#include <juce_core/juce_core.h>

#ifdef JUCE_MAC
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#endif

PythonProcessManager::PythonProcessManager()
    : isRunning_(false)
    , shouldStop(false)
{
}

PythonProcessManager::~PythonProcessManager()
{
    shutdown();
}

bool PythonProcessManager::initialize()
{
    if (isRunning_)
        return true;
    
    if (!startProcess())
        return false;
    
    // Give process time to start
    juce::Thread::sleep(1000);
    
    if (!connectToProcess())
    {
        shutdown();
        return false;
    }
    
    // Test connection
    juce::var request;
    request.getDynamicObject()->setProperty("cmd", "ping");
    
    juce::var response;
    if (!sendRequest(request, response))
    {
        lastError = "Failed to ping feature extractor service";
        shutdown();
        return false;
    }
    
    if (response["status"].toString() != "ok" || response["message"].toString() != "pong")
    {
        lastError = "Invalid ping response from feature extractor";
        shutdown();
        return false;
    }
    
    isRunning_ = true;
    
    // Start monitor thread
    shouldStop = false;
    monitorThread = std::thread(&PythonProcessManager::monitorProcess, this);
    
    DBG("Python feature extractor process started successfully");
    return true;
}

void PythonProcessManager::shutdown()
{
    if (!isRunning_)
        return;
    
    isRunning_ = false;
    shouldStop = true;
    
    // Send shutdown command
    if (socket && socket->isConnected())
    {
        juce::var request;
        request.getDynamicObject()->setProperty("cmd", "shutdown");
        juce::var response;
        sendRequest(request, response);
    }
    
    // Wait for monitor thread
    if (monitorThread.joinable())
        monitorThread.join();
    
    // Close socket
    if (socket)
    {
        socket->close();
        socket.reset();
    }
    
    // Terminate process if still running
    if (process && process->isRunning())
    {
        process->kill();
        process.reset();
    }
    
    // Clean up any remaining shared memory
#ifdef JUCE_MAC
    {
        std::lock_guard<std::mutex> lock(shmMutex);
        for (auto& shm : activeSharedMemories)
        {
            if (shm.ptr)
                munmap(shm.ptr, shm.size);
            if (shm.fd >= 0)
                close(shm.fd);
            shm_unlink(shm.name.c_str());
        }
        activeSharedMemories.clear();
    }
#endif
    
    DBG("Python feature extractor process shut down");
}

bool PythonProcessManager::isRunning() const
{
    return isRunning_ && process && process->isRunning();
}

juce::File PythonProcessManager::findExecutable() const
{
    // Get the plugin bundle path
    auto bundlePath = juce::File::getSpecialLocation(juce::File::currentApplicationFile);
    
    // Navigate to Resources/FeatureExtractors
    juce::File resourcesDir;
    if (bundlePath.getFileExtension() == ".vst3" || bundlePath.getFileExtension() == ".component")
    {
        resourcesDir = bundlePath.getChildFile("Contents").getChildFile("Resources");
    }
    else
    {
        // For development
        resourcesDir = bundlePath.getParentDirectory().getParentDirectory()
                                 .getChildFile("Resources");
    }
    
    auto extractorsDir = resourcesDir.getChildFile("FeatureExtractors");
    
    // Determine the appropriate executable name
    juce::String executableName;
    
#if JUCE_MAC
    #if JUCE_ARCH_ARM64
        executableName = "feature_extractor_macos_arm64";
    #else
        executableName = "feature_extractor_macos_x64";
    #endif
#elif JUCE_WINDOWS
    executableName = "feature_extractor_windows.exe";
#endif
    
    auto executablePath = extractorsDir.getChildFile(executableName);
    
    if (!executablePath.exists())
    {
        // Fallback to development path
        auto devPath = juce::File::getCurrentWorkingDirectory()
                              .getChildFile("Resources")
                              .getChildFile("FeatureExtractors")
                              .getChildFile(executableName);
        if (devPath.exists())
            return devPath;
    }
    
    return executablePath;
}

bool PythonProcessManager::startProcess()
{
    auto executable = findExecutable();
    
    if (!executable.exists())
    {
        lastError = "Feature extractor executable not found: " + executable.getFullPathName();
        DBG(lastError);
        return false;
    }
    
    process = std::make_unique<juce::ChildProcess>();
    
    // Start the process with port argument
    juce::StringArray args;
    args.add(executable.getFullPathName());
    args.add(juce::String(DEFAULT_PORT));
    
    if (!process->start(args))
    {
        lastError = "Failed to start feature extractor process";
        process.reset();
        return false;
    }
    
    DBG("Started feature extractor process: " << executable.getFullPathName());
    return true;
}

bool PythonProcessManager::connectToProcess()
{
    socket = std::make_unique<juce::StreamingSocket>();
    
    // Try to connect with timeout
    auto startTime = juce::Time::getCurrentTime();
    
    while ((juce::Time::getCurrentTime() - startTime).inMilliseconds() < CONNECTION_TIMEOUT_MS)
    {
        if (socket->connect("127.0.0.1", DEFAULT_PORT, 100))
        {
            DBG("Connected to feature extractor on port " << DEFAULT_PORT);
            return true;
        }
        
        juce::Thread::sleep(100);
    }
    
    lastError = "Failed to connect to feature extractor service";
    socket.reset();
    return false;
}

bool PythonProcessManager::sendRequest(const juce::var& request, juce::var& response)
{
    std::lock_guard<std::mutex> lock(socketMutex);
    
    if (!socket || !socket->isConnected())
        return false;
    
    // Convert request to JSON
    auto jsonStr = juce::JSON::toString(request);
    auto jsonData = jsonStr.toRawUTF8();
    auto jsonLen = jsonStr.getNumBytesAsUTF8();
    
    // Send length (4 bytes, big-endian)
    uint32_t msgLen = juce::ByteOrder::swapIfLittleEndian((uint32_t)jsonLen);
    if (socket->write(&msgLen, 4) != 4)
        return false;
    
    // Send JSON data
    if (socket->write(jsonData, (int)jsonLen) != (int)jsonLen)
        return false;
    
    // Read response length with timeout
    uint32_t responseLen;
    if (!socket->waitUntilReady(true, 5000)) // 5 second timeout
    {
        DBG("PythonProcessManager: Timeout waiting for response");
        return false;
    }
    if (socket->read(&responseLen, 4, true) != 4)
        return false;
    
    responseLen = juce::ByteOrder::swapIfLittleEndian(responseLen);
    
    // Read response data with timeout
    juce::MemoryBlock responseData(responseLen);
    if (!socket->waitUntilReady(true, 10000)) // 10 second timeout for data
    {
        DBG("PythonProcessManager: Timeout waiting for response data");
        return false;
    }
    if (socket->read(responseData.getData(), (int)responseLen, true) != (int)responseLen)
        return false;
    
    // Parse response
    juce::String responseStr((const char*)responseData.getData(), responseLen);
    response = juce::JSON::parse(responseStr);
    
    return response.isObject();
}

void PythonProcessManager::monitorProcess()
{
    while (!shouldStop)
    {
        if (process && !process->isRunning())
        {
            DBG("Feature extractor process died unexpectedly");
            isRunning_ = false;
            
            // Try to restart
            if (!shouldStop)
            {
                juce::Thread::sleep(1000);
                if (startProcess() && connectToProcess())
                {
                    isRunning_ = true;
                    DBG("Feature extractor process restarted");
                }
            }
        }
        
        juce::Thread::sleep(1000);
    }
}

std::vector<float> PythonProcessManager::extractFeatures(const std::vector<float>& audioData, 
                                                         double sampleRate)
{
    DBG("PythonProcessManager::extractFeatures called with " << audioData.size() << " samples");
    
    if (!isRunning())
    {
        DBG("PythonProcessManager: Process not running!");
        return std::vector<float>(17, 0.0f);
    }
    
    juce::var request;
    auto* obj = request.getDynamicObject();
    obj->setProperty("cmd", "extract_features");
    obj->setProperty("sample_rate", sampleRate);
    
#ifdef JUCE_MAC
    // Use shared memory for better performance
    auto shmName = createSharedMemory(audioData);
    if (!shmName.empty())
    {
        obj->setProperty("shm_name", juce::String(shmName));
        obj->setProperty("num_samples", (int)audioData.size());
    }
    else
#endif
    {
        // Fallback to direct transfer
        juce::var audioArray;
        for (float sample : audioData)
            audioArray.append(sample);
        obj->setProperty("audio_data", audioArray);
    }
    
    DBG("PythonProcessManager: Sending feature extraction request...");
    juce::var response;
    if (!sendRequest(request, response))
    {
        DBG("Failed to send feature extraction request");
        return std::vector<float>(17, 0.0f);
    }
    DBG("PythonProcessManager: Received response from feature extractor");
    
    if (response["status"].toString() != "ok")
    {
        DBG("Feature extraction failed: " << response["message"].toString());
        return std::vector<float>(17, 0.0f);
    }
    
    // Extract features from response
    std::vector<float> features;
    auto featuresArray = response["features"];
    if (featuresArray.isArray())
    {
        for (int i = 0; i < featuresArray.size(); ++i)
        {
            features.push_back((float)featuresArray[i]);
        }
    }
    
#ifdef JUCE_MAC
    // Clean up shared memory
    if (!shmName.empty())
        cleanupSharedMemory(shmName);
#endif
    
    return features;
}

#ifdef JUCE_MAC
std::string PythonProcessManager::createSharedMemory(const std::vector<float>& audioData)
{
    std::lock_guard<std::mutex> lock(shmMutex);
    
    // Generate unique name
    auto name = "/vtr_shm_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt()).toStdString();
    
    // Calculate size
    size_t size = audioData.size() * sizeof(float);
    
    // Create shared memory
    int fd = shm_open(name.c_str(), O_CREAT | O_RDWR, 0666);
    if (fd < 0)
        return "";
    
    // Set size
    if (ftruncate(fd, size) < 0)
    {
        close(fd);
        shm_unlink(name.c_str());
        return "";
    }
    
    // Map memory
    void* ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (ptr == MAP_FAILED)
    {
        close(fd);
        shm_unlink(name.c_str());
        return "";
    }
    
    // Copy audio data
    memcpy(ptr, audioData.data(), size);
    
    // Store info for cleanup
    activeSharedMemories.push_back({ptr, size, fd, name});
    
    return name;
}

void PythonProcessManager::cleanupSharedMemory(const std::string& shmName)
{
    std::lock_guard<std::mutex> lock(shmMutex);
    
    auto it = std::find_if(activeSharedMemories.begin(), activeSharedMemories.end(),
                          [&shmName](const SharedMemoryInfo& info) { return info.name == shmName; });
    
    if (it != activeSharedMemories.end())
    {
        munmap(it->ptr, it->size);
        close(it->fd);
        shm_unlink(it->name.c_str());
        activeSharedMemories.erase(it);
    }
}
#endif