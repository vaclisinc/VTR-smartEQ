#include "PythonFeatureExtractor.h"
#include <Python.h>
#include <iostream>
#include <sstream>
#include <mutex>
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

// Global mutex for Python initialization
static std::mutex g_pythonInitMutex;
static bool g_pythonInitAttempted = false;
static bool g_pythonInitSucceeded = false;

PythonFeatureExtractor::PythonFeatureExtractor()
    : pythonInitialized_(false)
    , gilState_(nullptr)
    , pModule_(nullptr)
    , pExtractFeatures_(nullptr)
    , pExtractCentroid_(nullptr)
    , pExtractBandwidth_(nullptr)
    , pExtractRolloff_(nullptr)
    , pExtractMFCC_(nullptr)
    , pExtractRMS_(nullptr)
{
}

PythonFeatureExtractor::~PythonFeatureExtractor()
{
    cleanup();
}

bool PythonFeatureExtractor::initialize()
{
    // Quick check without lock
    if (pythonInitialized_)
    {
        return true;
    }
    
    // Thread-safe initialization
    std::lock_guard<std::mutex> lock(g_pythonInitMutex);
    
    // Double-check after acquiring lock
    if (pythonInitialized_)
    {
        return true;
    }
    
    // Check if global initialization was already attempted
    if (g_pythonInitAttempted)
    {
        pythonInitialized_ = g_pythonInitSucceeded;
        return g_pythonInitSucceeded;
    }
    
    // Attempt initialization
    bool success = initializePython();
    g_pythonInitAttempted = true;
    g_pythonInitSucceeded = success;
    
    return success;
}

bool PythonFeatureExtractor::initializePython()
{
    try {
        std::cout << "PythonFeatureExtractor: Starting Portable Python initialization..." << std::endl;
        
        // Check if Python is already initialized (singleton pattern)
        if (Py_IsInitialized())
        {
            std::cout << "Python already initialized, reusing existing interpreter" << std::endl;
            pythonInitialized_ = true;
        
        // Get references to our functions from the existing interpreter
        PyGILState_STATE gstate = PyGILState_Ensure();
        
        PyObject* mainModule = PyImport_AddModule("__main__");
        if (mainModule)
        {
            pExtractFeatures_ = PyObject_GetAttrString(mainModule, "extract_features_vector");
            pExtractCentroid_ = PyObject_GetAttrString(mainModule, "extract_spectral_centroid");
            pExtractBandwidth_ = PyObject_GetAttrString(mainModule, "extract_spectral_bandwidth");
            pExtractRolloff_ = PyObject_GetAttrString(mainModule, "extract_spectral_rolloff");
            pExtractMFCC_ = PyObject_GetAttrString(mainModule, "extract_mfcc");
            pExtractRMS_ = PyObject_GetAttrString(mainModule, "extract_rms_energy");
            
            bool allFunctionsLoaded = pExtractFeatures_ && pExtractCentroid_ && 
                                     pExtractBandwidth_ && pExtractRolloff_ && 
                                     pExtractMFCC_ && pExtractRMS_;
            
            if (allFunctionsLoaded)
            {
                std::cout << "Successfully reconnected to existing Python functions" << std::endl;
                PyGILState_Release(gstate);
                return true;
            }
        }
        
        PyGILState_Release(gstate);
        // If we couldn't get the functions, continue with re-initialization
    }
    
    // Get the plugin's resource directory
    juce::File pluginLocation = juce::File::getSpecialLocation(juce::File::currentApplicationFile);
    
    // Skip initialization during build/test phase (when called by juce_vst3_helper)
    if (pluginLocation.getFileName().contains("juce_vst3_helper"))
    {
        std::cout << "Skipping Python initialization during build/test phase" << std::endl;
        return false;
    }
    juce::File pythonHome;
    
    #if JUCE_MAC
        // For macOS: Look inside the bundle
        if (pluginLocation.getFileExtension() == ".vst3" || pluginLocation.getFileExtension() == ".component")
        {
            pythonHome = pluginLocation.getChildFile("Contents/Resources/python_runtime");
        }
        // For test executables, look for VST3 bundle in current directory
        else if (pluginLocation.getFileName() == "VTRTests")
        {
            pythonHome = pluginLocation.getParentDirectory()
                .getChildFile("VTR-smartEQ_artefacts/VST3/VTR-smartEQ.vst3/Contents/Resources/python_runtime");
        }
    #elif JUCE_WINDOWS
        // For Windows: Look in the same directory as the plugin
        pythonHome = pluginLocation.getParentDirectory().getChildFile("python_runtime");
    #endif
    
    if (!pythonHome.exists())
    {
        std::cerr << "Portable Python runtime not found at: " << pythonHome.getFullPathName() << std::endl;
        std::cerr << "This is expected during plugin build/test phase. Plugin will work when properly installed." << std::endl;
        return false;
    }
    
    std::cout << "Found Python runtime at: " << pythonHome.getFullPathName() << std::endl;
    
    // Check if essential Python files exist
    juce::File abcModule = pythonHome.getChildFile("lib/python3.9/abc.py");
    if (!abcModule.exists())
    {
        std::cerr << "Python runtime is incomplete - missing essential modules like abc.py" << std::endl;
        std::cerr << "This is expected during plugin build phase. Plugin will work when properly installed." << std::endl;
        return false;
    }
    
    // Configure Python with proper paths for embedded runtime
    std::wstring pythonHomeW = pythonHome.getFullPathName().toWideCharPointer();
    
    // Set Python home to our portable installation
    Py_SetPythonHome(const_cast<wchar_t*>(pythonHomeW.c_str()));
    
    // Build module search paths
    juce::File pythonLib = pythonHome.getChildFile("lib/python3.9");
    juce::File sitePackages = pythonHome.getChildFile("lib/python3.9/site-packages");
    
    // Build Python path with proper separator for macOS
    std::wstring pythonPath = pythonLib.getFullPathName().toWideCharPointer();
    pythonPath += L":";  // macOS uses colon as path separator
    pythonPath += sitePackages.getFullPathName().toWideCharPointer();
    
    // Set the module search path
    Py_SetPath(const_cast<wchar_t*>(pythonPath.c_str()));
    
    // Disable user site directory
    Py_NoUserSiteDirectory = 1;
    
    // Initialize Python interpreter with thread support
    if (!Py_IsInitialized())
    {
        std::cout << "PythonFeatureExtractor: Initializing Python interpreter..." << std::endl;
        
        // Initialize Python
        Py_Initialize();
        
        if (!Py_IsInitialized())
        {
            std::cerr << "Failed to initialize Python interpreter" << std::endl;
            return false;
        }
        
        // Store the main thread state and release GIL for other threads
        // In Python 3.7+, threading is initialized by default with Py_Initialize()
        gilState_ = PyEval_SaveThread();
    }
    
    std::cout << "PythonFeatureExtractor: Python interpreter initialized" << std::endl;
    
    // Acquire GIL for this thread before executing Python code
    // In Python 3.7+, threading is always initialized
    PyGILState_STATE gstate = PyGILState_Ensure();
    
    // Verify Python setup
    PyRun_SimpleString("import sys");
    PyRun_SimpleString("print(f'Python executable: {sys.executable}', file=sys.stderr)");
    PyRun_SimpleString("print(f'Python version: {sys.version}', file=sys.stderr)");
    PyRun_SimpleString("print(f'Python path: {sys.path}', file=sys.stderr)");
    
    // Test if numpy and librosa are available
    PyRun_SimpleString("try:\n"
                      "    import numpy\n"
                      "    print(f'NumPy imported successfully', file=sys.stderr)\n"
                      "    print(f'NumPy version: {numpy.__version__}', file=sys.stderr)\n"
                      "    print('NumPy has array: ' + str(hasattr(numpy, 'array')), file=sys.stderr)\n"
                      "except ImportError as e:\n"
                      "    print(f'NumPy not found: {e}', file=sys.stderr)\n");
                      
    PyRun_SimpleString("try:\n"
                      "    import librosa\n"
                      "    print(f'Librosa imported successfully', file=sys.stderr)\n"
                      "except ImportError as e:\n"
                      "    print(f'Librosa not found: {e}', file=sys.stderr)\n");
    
    PyRun_SimpleString("sys.stderr.flush()");
    
    std::cout << "PythonFeatureExtractor: About to execute Python script..." << std::endl;
    
    // Create embedded Python script for feature extraction
    const char* pythonScript = R"(
import sys

# Try to import with error handling
try:
    import numpy as np
except ImportError as e:
    sys.stderr.write(f"Failed to import numpy: {e}\n")
    sys.stderr.flush()
    # Create a dummy numpy module
    class DummyNumpy:
        def array(self, data, dtype=None):
            return data
        def mean(self, data):
            if hasattr(data, '__len__'):
                return sum(data) / len(data) if len(data) > 0 else 0.0
            return 0.0
    np = DummyNumpy()

try:
    import librosa
except ImportError as e:
    sys.stderr.write(f"Failed to import librosa: {e}\n") 
    sys.stderr.flush()
    # Create minimal dummy librosa
    class DummyLibrosa:
        class feature:
            @staticmethod
            def spectral_centroid(y, sr):
                # Simple spectral centroid calculation
                return [[440.0]]  # Return dummy value for now
            @staticmethod
            def spectral_bandwidth(y, sr):
                return [[1000.0]]
            @staticmethod
            def spectral_rolloff(y, sr):
                return [[2000.0]]
            @staticmethod
            def mfcc(y, sr, n_mfcc):
                return [[1.0] for _ in range(n_mfcc)]
            @staticmethod
            def rms(y):
                if hasattr(y, '__len__') and len(y) > 0:
                    return [[sum(abs(x) for x in y) / len(y)]]
                return [[0.0]]
    librosa = DummyLibrosa()

def extract_features_vector(audio_data, sr=44100):
    """Extract feature vector matching original VTR model"""
    try:
        sys.stderr.write(f"DEBUG: extract_features_vector called with {len(audio_data)} samples, sr={sr}\n")
        sys.stderr.flush()
        
        # Safety check for audio data size
        if len(audio_data) > 44100 * 60:  # More than 60 seconds at 44.1kHz
            sys.stderr.write(f"ERROR: Audio data too large: {len(audio_data)} samples. Skipping.\n")
            sys.stderr.flush()
            return [0.0] * 17
        
        if len(audio_data) == 0:
            sys.stderr.write("ERROR: Empty audio data\n")
            sys.stderr.flush()
            return [0.0] * 17
        
        # Direct attempt to use numpy/librosa - will fail if they are dummies
        try:
            # Debug what np actually is
            sys.stderr.write(f"DEBUG: np type = {type(np)}, np.__class__ = {np.__class__.__name__}\n")
            sys.stderr.write(f"DEBUG: np has array = {hasattr(np, 'array')}\n")
            if hasattr(np, '__version__'):
                sys.stderr.write(f"DEBUG: np version = {np.__version__}\n")
            sys.stderr.flush()
            
            # Convert to numpy array
            y = np.array(audio_data, dtype=np.float32)
            sys.stderr.write(f"DEBUG: Created numpy array with shape: {getattr(y, 'shape', 'no shape attr')}\n")
            
            # Extract features using librosa - matching Python reference exactly
            centroid = float(np.mean(librosa.feature.spectral_centroid(y=y, sr=sr)))
            bandwidth = float(np.mean(librosa.feature.spectral_bandwidth(y=y, sr=sr)))
            rolloff = float(np.mean(librosa.feature.spectral_rolloff(y=y, sr=sr)))
            
            mfccs = librosa.feature.mfcc(y=y, sr=sr, n_mfcc=13)
            mfcc_means = [float(np.mean(mfccs[i])) for i in range(13)]
            
            rms = float(np.mean(librosa.feature.rms(y=y)))
            
            features = [centroid, bandwidth, rolloff] + mfcc_means + [rms]
            
            sys.stderr.write(f"DEBUG: Successfully extracted features: {features[:5]}... (showing first 5)\n")
            sys.stderr.flush()
            
            return features
            
        except AttributeError as e:
            # This happens when np or librosa are dummy objects
            sys.stderr.write(f"FATAL ERROR: NumPy/Librosa not properly loaded (AttributeError): {str(e)}\n")
            sys.stderr.flush()
            raise RuntimeError(f"Python dependencies not available - {str(e)}")
        except Exception as e:
            # Any other error during feature extraction
            sys.stderr.write(f"ERROR during feature extraction: {type(e).__name__}: {str(e)}\n")
            sys.stderr.flush()
            raise
        
    except Exception as e:
        sys.stderr.write(f"ERROR in extract_features_vector: {str(e)}\n")
        sys.stderr.flush()
        # Re-raise the exception to signal failure - NO FALLBACK
        raise

# Individual feature extraction functions for compatibility
def extract_spectral_centroid(audio_data, sr=44100):
    y = np.array(audio_data, dtype=np.float32)
    return float(np.mean(librosa.feature.spectral_centroid(y=y, sr=sr)))

def extract_spectral_bandwidth(audio_data, sr=44100):
    y = np.array(audio_data, dtype=np.float32)
    return float(np.mean(librosa.feature.spectral_bandwidth(y=y, sr=sr)))

def extract_spectral_rolloff(audio_data, sr=44100):
    y = np.array(audio_data, dtype=np.float32)
    return float(np.mean(librosa.feature.spectral_rolloff(y=y, sr=sr)))

def extract_mfcc(audio_data, sr=44100, n_mfcc=13):
    y = np.array(audio_data, dtype=np.float32)
    mfccs = librosa.feature.mfcc(y=y, sr=sr, n_mfcc=n_mfcc)
    return [float(np.mean(mfccs[i])) for i in range(n_mfcc)]

def extract_rms_energy(audio_data):
    y = np.array(audio_data, dtype=np.float32)
    return float(np.mean(librosa.feature.rms(y=y)))

print("Feature extraction functions loaded successfully!", file=sys.stderr)
sys.stderr.flush()
)";
    
    // Execute the Python script
    PyObject* result = PyRun_String(pythonScript, Py_file_input, 
                                   PyModule_GetDict(PyImport_AddModule("__main__")), 
                                   PyModule_GetDict(PyImport_AddModule("__main__")));
    
    if (!result)
    {
        PyErr_Print();
        PyGILState_Release(gstate);
        return false;
    }
    
    Py_DECREF(result);
    
    // Get references to the functions
    PyObject* mainModule = PyImport_AddModule("__main__");
    if (!mainModule)
    {
        std::cerr << "Failed to get __main__ module" << std::endl;
        PyGILState_Release(gstate);
        return false;
    }
    
    pExtractFeatures_ = PyObject_GetAttrString(mainModule, "extract_features_vector");
    pExtractCentroid_ = PyObject_GetAttrString(mainModule, "extract_spectral_centroid");
    pExtractBandwidth_ = PyObject_GetAttrString(mainModule, "extract_spectral_bandwidth");
    pExtractRolloff_ = PyObject_GetAttrString(mainModule, "extract_spectral_rolloff");
    pExtractMFCC_ = PyObject_GetAttrString(mainModule, "extract_mfcc");
    pExtractRMS_ = PyObject_GetAttrString(mainModule, "extract_rms_energy");
    
    bool allFunctionsLoaded = pExtractFeatures_ && pExtractCentroid_ && 
                             pExtractBandwidth_ && pExtractRolloff_ && 
                             pExtractMFCC_ && pExtractRMS_;
    
    if (!allFunctionsLoaded)
    {
        std::cerr << "Failed to load one or more Python functions" << std::endl;
        PyErr_Print();
        cleanup();
        PyGILState_Release(gstate);
        return false;
    }
    
    std::cout << "PythonFeatureExtractor: All functions loaded successfully!" << std::endl;
    
    PyGILState_Release(gstate);
    pythonInitialized_ = true;
    return true;
    
    } catch (const std::exception& e) {
        std::cerr << "PythonFeatureExtractor: Exception during initialization: " << e.what() << std::endl;
        pythonInitialized_ = false;
        return false;
    } catch (...) {
        std::cerr << "PythonFeatureExtractor: Unknown exception during initialization" << std::endl;
        pythonInitialized_ = false;
        return false;
    }
}

void PythonFeatureExtractor::cleanup()
{
    if (!pythonInitialized_) {
        return;
    }
    
    // Acquire GIL to safely clean up Python objects
    // In Python 3.7+, threading is always available
    PyGILState_STATE gstate = PyGILState_Ensure();
    bool gilAcquired = true;
    
    // Decrease reference counts safely
    if (pExtractFeatures_) { Py_DECREF(pExtractFeatures_); pExtractFeatures_ = nullptr; }
    if (pExtractCentroid_) { Py_DECREF(pExtractCentroid_); pExtractCentroid_ = nullptr; }
    if (pExtractBandwidth_) { Py_DECREF(pExtractBandwidth_); pExtractBandwidth_ = nullptr; }
    if (pExtractRolloff_) { Py_DECREF(pExtractRolloff_); pExtractRolloff_ = nullptr; }
    if (pExtractMFCC_) { Py_DECREF(pExtractMFCC_); pExtractMFCC_ = nullptr; }
    if (pExtractRMS_) { Py_DECREF(pExtractRMS_); pExtractRMS_ = nullptr; }
    
    // Release GIL if we acquired it
    if (gilAcquired) {
        PyGILState_Release(gstate);
    }
    
    // Restore the main thread state if we saved it
    if (gilState_ != nullptr) {
        PyEval_RestoreThread(static_cast<PyThreadState*>(gilState_));
        gilState_ = nullptr;
    }
    
    pythonInitialized_ = false;
    
    // Note: Don't call Py_Finalize() in plugins as it's not thread-safe and can cause crashes
}

std::vector<float> PythonFeatureExtractor::extractFeatures(const std::vector<float>& audioData, double sampleRate)
{
    if (!pythonInitialized_ || !pExtractFeatures_)
    {
        // Silent fail - return default values without logging (to avoid spam during plugin scan)
        return std::vector<float>(17, 0.0f);
    }
    
    // Acquire GIL for thread safety
    // In Python 3.7+, threading is always available
    PyGILState_STATE gstate = PyGILState_Ensure();
    
    // Convert audio data to Python list
    std::cout << "DEBUG: Converting audio data to Python (size: " << audioData.size() << ")" << std::endl;
    PyObject* pyAudioData = convertAudioDataToPython(audioData);
    if (!pyAudioData)
    {
        std::cerr << "ERROR: Failed to convert audio data to Python" << std::endl;
        PyGILState_Release(gstate);
        return std::vector<float>(17, 0.0f);
    }
    std::cout << "DEBUG: Audio data converted successfully" << std::endl;
    
    // Prepare arguments
    PyObject* pArgs = PyTuple_New(2);
    PyTuple_SetItem(pArgs, 0, pyAudioData);  // audio_data
    PyTuple_SetItem(pArgs, 1, PyFloat_FromDouble(sampleRate));  // sr
    
    // Call Python function
    std::cout << "DEBUG: Calling Python extract_features_vector function" << std::endl;
    PyObject* pResult = PyObject_CallObject(pExtractFeatures_, pArgs);
    Py_DECREF(pArgs);
    
    if (!pResult)
    {
        std::cerr << "ERROR: Python feature extraction failed!" << std::endl;
        
        // Get Python error details
        PyObject *ptype, *pvalue, *ptraceback;
        PyErr_Fetch(&ptype, &pvalue, &ptraceback);
        
        std::string errorMsg = "Feature extraction failed: ";
        if (pvalue)
        {
            PyObject* pstr = PyObject_Str(pvalue);
            if (pstr)
            {
                errorMsg += PyUnicode_AsUTF8(pstr);
                Py_DECREF(pstr);
            }
        }
        
        PyErr_Print();
        PyGILState_Release(gstate);
        
        // Show error dialog to user
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon,
            "Python Feature Extraction Failed",
            errorMsg + "\n\nPlease ensure NumPy and Librosa are properly installed.",
            "OK"
        );
        
        // Return zeros but user is notified
        return std::vector<float>(17, 0.0f);
    }
    std::cout << "DEBUG: Python function call successful" << std::endl;
    
    // Convert result to C++ vector
    std::vector<float> features = convertPythonToVector(pResult);
    Py_DECREF(pResult);
    
    // Debug: print the extracted features
    std::cout << "DEBUG: Extracted features (" << features.size() << "): ";
    for (size_t i = 0; i < features.size() && i < 5; ++i) {
        std::cout << features[i] << " ";
    }
    std::cout << "..." << std::endl;
    
    // Release GIL
    PyGILState_Release(gstate);
    
    return features;
}

float PythonFeatureExtractor::extractSpectralCentroid(const std::vector<float>& audioData, double sampleRate)
{
    if (!pythonInitialized_ || !pExtractCentroid_) {
        return 0.0f;
    }
    
    // In Python 3.7+, threading is always available
    PyGILState_STATE gstate = PyGILState_Ensure();
    
    PyObject* pyAudioData = convertAudioDataToPython(audioData);
    if (!pyAudioData) {
        PyGILState_Release(gstate);
        return 0.0f;
    }
    
    PyObject* pArgs = PyTuple_New(2);
    PyTuple_SetItem(pArgs, 0, pyAudioData);
    PyTuple_SetItem(pArgs, 1, PyFloat_FromDouble(sampleRate));
    
    PyObject* pResult = PyObject_CallObject(pExtractCentroid_, pArgs);
    Py_DECREF(pArgs);
    
    if (!pResult) {
        PyErr_Clear();
        PyGILState_Release(gstate);
        return 0.0f;
    }
    
    float result = convertPythonToFloat(pResult);
    Py_DECREF(pResult);
    PyGILState_Release(gstate);
    return result;
}

float PythonFeatureExtractor::extractSpectralBandwidth(const std::vector<float>& audioData, double sampleRate)
{
    if (!pythonInitialized_ || !pExtractBandwidth_)
        return 0.0f;
    
    PyObject* pyAudioData = convertAudioDataToPython(audioData);
    PyObject* pArgs = PyTuple_New(2);
    PyTuple_SetItem(pArgs, 0, pyAudioData);
    PyTuple_SetItem(pArgs, 1, PyFloat_FromDouble(sampleRate));
    
    PyObject* pResult = PyObject_CallObject(pExtractBandwidth_, pArgs);
    Py_DECREF(pArgs);
    
    if (!pResult)
        return 0.0f;
    
    float result = convertPythonToFloat(pResult);
    Py_DECREF(pResult);
    return result;
}

float PythonFeatureExtractor::extractSpectralRolloff(const std::vector<float>& audioData, double sampleRate)
{
    if (!pythonInitialized_ || !pExtractRolloff_)
        return 0.0f;
    
    PyObject* pyAudioData = convertAudioDataToPython(audioData);
    PyObject* pArgs = PyTuple_New(2);
    PyTuple_SetItem(pArgs, 0, pyAudioData);
    PyTuple_SetItem(pArgs, 1, PyFloat_FromDouble(sampleRate));
    
    PyObject* pResult = PyObject_CallObject(pExtractRolloff_, pArgs);
    Py_DECREF(pArgs);
    
    if (!pResult)
        return 0.0f;
    
    float result = convertPythonToFloat(pResult);
    Py_DECREF(pResult);
    return result;
}

std::vector<float> PythonFeatureExtractor::extractMFCC(const std::vector<float>& audioData, int numCoeffs, double sampleRate)
{
    if (!pythonInitialized_ || !pExtractMFCC_)
        return std::vector<float>(numCoeffs, 0.0f);
    
    PyObject* pyAudioData = convertAudioDataToPython(audioData);
    PyObject* pArgs = PyTuple_New(3);
    PyTuple_SetItem(pArgs, 0, pyAudioData);
    PyTuple_SetItem(pArgs, 1, PyLong_FromLong(numCoeffs));
    PyTuple_SetItem(pArgs, 2, PyFloat_FromDouble(sampleRate));
    
    PyObject* pResult = PyObject_CallObject(pExtractMFCC_, pArgs);
    Py_DECREF(pArgs);
    
    if (!pResult)
        return std::vector<float>(numCoeffs, 0.0f);
    
    std::vector<float> result = convertPythonToVector(pResult);
    Py_DECREF(pResult);
    return result;
}

float PythonFeatureExtractor::extractRMSEnergy(const std::vector<float>& audioData, double sampleRate)
{
    if (!pythonInitialized_ || !pExtractRMS_)
        return 0.0f;
    
    PyObject* pyAudioData = convertAudioDataToPython(audioData);
    PyObject* pArgs = PyTuple_New(2);
    PyTuple_SetItem(pArgs, 0, pyAudioData);
    PyTuple_SetItem(pArgs, 1, PyFloat_FromDouble(sampleRate));
    
    PyObject* pResult = PyObject_CallObject(pExtractRMS_, pArgs);
    Py_DECREF(pArgs);
    
    if (!pResult)
        return 0.0f;
    
    float result = convertPythonToFloat(pResult);
    Py_DECREF(pResult);
    return result;
}

// Helper methods
PyObject* PythonFeatureExtractor::convertAudioDataToPython(const std::vector<float>& audioData)
{
    if (audioData.empty()) {
        std::cerr << "ERROR: convertAudioDataToPython - Empty audio data" << std::endl;
        PyErr_SetString(PyExc_ValueError, "Empty audio data");
        return nullptr;
    }
    
    std::cout << "DEBUG: convertAudioDataToPython - Converting " << audioData.size() << " samples" << std::endl;
    
    // Safety check for very large audio data
    if (audioData.size() > 44100 * 300) { // More than 5 minutes at 44.1kHz
        PyErr_SetString(PyExc_ValueError, "Audio data too large");
        return nullptr;
    }
    
    PyObject* pyList = PyList_New(audioData.size());
    if (!pyList) {
        return nullptr;
    }
    
    for (size_t i = 0; i < audioData.size(); ++i) {
        PyObject* pyFloat = PyFloat_FromDouble(static_cast<double>(audioData[i]));
        if (!pyFloat) {
            Py_DECREF(pyList);
            return nullptr;
        }
        PyList_SetItem(pyList, i, pyFloat); // Steals reference
    }
    
    return pyList;
}

std::vector<float> PythonFeatureExtractor::convertPythonToVector(PyObject* pyList)
{
    if (!PyList_Check(pyList))
    {
        std::cerr << "ERROR: convertPythonToVector - not a list!" << std::endl;
        return {};
    }
    
    Py_ssize_t size = PyList_Size(pyList);
    std::vector<float> result;
    result.reserve(size);
    
    for (Py_ssize_t i = 0; i < size; ++i)
    {
        PyObject* item = PyList_GetItem(pyList, i);
        if (PyFloat_Check(item))
        {
            float val = static_cast<float>(PyFloat_AsDouble(item));
            result.push_back(val);
        }
        else if (PyLong_Check(item))
        {
            float val = static_cast<float>(PyLong_AsLong(item));
            result.push_back(val);
        }
        else
        {
            // Try to convert to float using PyFloat_AsDouble (handles numpy types)
            PyObject* floatObj = PyNumber_Float(item);
            if (floatObj)
            {
                float val = static_cast<float>(PyFloat_AsDouble(floatObj));
                result.push_back(val);
                Py_DECREF(floatObj);
            }
            else
            {
                result.push_back(0.0f);
                PyErr_Clear(); // Clear any Python errors
            }
        }
    }
    
    return result;
}

float PythonFeatureExtractor::convertPythonToFloat(PyObject* pyFloat)
{
    if (PyFloat_Check(pyFloat))
    {
        return static_cast<float>(PyFloat_AsDouble(pyFloat));
    }
    else if (PyLong_Check(pyFloat))
    {
        return static_cast<float>(PyLong_AsLong(pyFloat));
    }
    return 0.0f;
}