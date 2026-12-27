#include <iostream>
#include <Python.h>

int main() {
    std::cout << "Testing Python initialization..." << std::endl;
    
    // Set Python home
    const char* pythonHome = "/Users/vaclis./Documents/project/VTR-plugin/build/VTR-smartEQ_artefacts/Release/VST3/VTR-smartEQ.vst3/Contents/Resources/python_runtime";
    Py_SetPythonHome(Py_DecodeLocale(pythonHome, NULL));
    
    // Initialize Python
    Py_Initialize();
    
    if (!Py_IsInitialized()) {
        std::cerr << "Failed to initialize Python!" << std::endl;
        return 1;
    }
    
    std::cout << "Python initialized successfully!" << std::endl;
    
    // Test basic imports
    PyRun_SimpleString("import sys");
    PyRun_SimpleString("print('Python version:', sys.version)");
    PyRun_SimpleString("import numpy");
    PyRun_SimpleString("print('NumPy imported successfully')");
    PyRun_SimpleString("import librosa");
    PyRun_SimpleString("print('Librosa imported successfully')");
    
    // Cleanup
    Py_Finalize();
    std::cout << "Test completed!" << std::endl;
    
    return 0;
}