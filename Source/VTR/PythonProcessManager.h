#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <memory>
#include <vector>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>

/**
 * Manages the external Python feature extractor process
 * Handles IPC communication via sockets and shared memory
 */
class PythonProcessManager
{
public:
    PythonProcessManager();
    ~PythonProcessManager();
    
    /** Initialize and start the Python process */
    bool initialize();
    
    /** Shutdown the Python process */
    void shutdown();
    
    /** Check if the process is running */
    bool isRunning() const;
    
    /** Extract features from audio data */
    std::vector<float> extractFeatures(const std::vector<float>& audioData, double sampleRate);
    
    /** Get last error message */
    juce::String getLastError() const { return lastError; }
    
private:
    /** Find the appropriate feature extractor executable */
    juce::File findExecutable() const;
    
    /** Start the Python process */
    bool startProcess();
    
    /** Connect to the process via socket */
    bool connectToProcess();
    
    /** Send request and receive response */
    bool sendRequest(const juce::var& request, juce::var& response);
    
    /** Monitor process health */
    void monitorProcess();
    
    /** Create shared memory for audio data */
    std::string createSharedMemory(const std::vector<float>& audioData);
    
    /** Clean up shared memory */
    void cleanupSharedMemory(const std::string& shmName);
    
private:
    std::unique_ptr<juce::ChildProcess> process;
    std::unique_ptr<juce::StreamingSocket> socket;
    
    std::atomic<bool> isRunning_;
    std::atomic<bool> shouldStop;
    
    std::thread monitorThread;
    std::mutex socketMutex;
    
    juce::String lastError;
    
    static constexpr int DEFAULT_PORT = 45678;
    static constexpr int CONNECTION_TIMEOUT_MS = 5000;
    static constexpr int REQUEST_TIMEOUT_MS = 1000;
    
    // Platform-specific shared memory handling
#ifdef JUCE_MAC
    struct SharedMemoryInfo
    {
        void* ptr;
        size_t size;
        int fd;
        std::string name;
    };
    std::vector<SharedMemoryInfo> activeSharedMemories;
    std::mutex shmMutex;
#endif
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PythonProcessManager)
};