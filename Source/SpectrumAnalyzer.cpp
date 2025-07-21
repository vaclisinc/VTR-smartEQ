#include "SpectrumAnalyzer.h"
#include <thread>

SpectrumAnalyzer::SpectrumAnalyzer()
    : fft(FFT_ORDER)
{
    // Initialize buffers
    inputFifo.resize(FFT_SIZE, 0.0f);
    outputFifo.resize(FFT_SIZE, 0.0f);
    inputFFTData.resize(FFT_SIZE * 2, 0.0f);
    outputFFTData.resize(FFT_SIZE * 2, 0.0f);
    
    // Initialize spectrum data (half of FFT size for real spectrum)
    const int spectrumSize = FFT_SIZE / 2;
    inputSpectrum.resize(spectrumSize, 0.0f);
    outputSpectrum.resize(spectrumSize, 0.0f);
    inputPeakHold.resize(spectrumSize, 0.0f);
    outputPeakHold.resize(spectrumSize, 0.0f);
    inputPeakTimer.resize(spectrumSize, 0.0f);
    outputPeakTimer.resize(spectrumSize, 0.0f);
    
    // Initialize VTR3 feature extraction
    latestFeatures.resize(TOTAL_FEATURES, 0.0f);
    featureUpdateInterval = static_cast<int>(UPDATE_RATE_HZ / featureUpdateRateHz);
    
    
    // Initialize the new feature extractor base system
    featureExtractorBase = FeatureExtractorBase::create();
    if (featureExtractorBase)
    {
        if (!featureExtractorBase->initialize())
        {
            DBG("Failed to initialize feature extractor!");
        }
        else
        {
            DBG("Feature extractor initialized: " << featureExtractorBase->getImplementationName());
        }
    }
}

void SpectrumAnalyzer::prepare(double sampleRateToUse, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    this->sampleRate = sampleRateToUse;
    
    // Calculate peak decay rate based on update rate and hold time
    const float updateInterval = 1.0f / UPDATE_RATE_HZ;
    peakDecayRate = updateInterval / PEAK_HOLD_TIME_SECONDS;
    
    // Reset buffers
    std::fill(inputFifo.begin(), inputFifo.end(), 0.0f);
    std::fill(outputFifo.begin(), outputFifo.end(), 0.0f);
    std::fill(inputPeakHold.begin(), inputPeakHold.end(), 0.0f);
    std::fill(outputPeakHold.begin(), outputPeakHold.end(), 0.0f);
    std::fill(inputPeakTimer.begin(), inputPeakTimer.end(), 0.0f);
    std::fill(outputPeakTimer.begin(), outputPeakTimer.end(), 0.0f);
    
    fifoIndex = 0;
    nextFFTBlockReady = false;
    
    
    // Feature extractor is already initialized with the new system
    // No need to reinitialize here
}

void SpectrumAnalyzer::processBlock(const juce::AudioBuffer<float>& inputBuffer, const juce::AudioBuffer<float>& outputBuffer)
{
    const int numSamples = inputBuffer.getNumSamples();
    const int numChannels = inputBuffer.getNumChannels();
    
    // Process samples into FIFO
    for (int sample = 0; sample < numSamples; ++sample)
    {
        // Mix channels to mono for spectrum analysis
        float inputSample = 0.0f;
        float outputSample = 0.0f;
        
        for (int channel = 0; channel < numChannels; ++channel)
        {
            inputSample += inputBuffer.getSample(channel, sample);
            outputSample += outputBuffer.getSample(channel, sample);
        }
        
        // Average the channels
        if (numChannels > 1)
        {
            inputSample /= numChannels;
            outputSample /= numChannels;
        }
        
        // Store in FIFO
        inputFifo[fifoIndex] = inputSample;
        outputFifo[fifoIndex] = outputSample;
        
        fifoIndex++;
        
        // Check if we have enough samples for FFT
        if (fifoIndex >= FFT_SIZE)
        {
            nextFFTBlockReady = true;
            fifoIndex = 0;
        }
    }
    
    // Perform FFT if we have enough data
    if (nextFFTBlockReady)
    {
        // Create temporary buffers for FFT
        float* inputData = inputFifo.data();
        float* outputData = outputFifo.data();
        
        juce::AudioBuffer<float> inputFFTBuffer(&inputData, 1, FFT_SIZE);
        juce::AudioBuffer<float> outputFFTBuffer(&outputData, 1, FFT_SIZE);
        
        performFFT(inputFFTBuffer, inputSpectrum);
        performFFT(outputFFTBuffer, outputSpectrum);
        
        // Update peak hold
        updatePeakHold(inputSpectrum, inputPeakHold);
        updatePeakHold(outputSpectrum, outputPeakHold);
        
        nextFFTBlockReady = false;
        
        // VTR3 Feature extraction (if enabled)
        if (featureExtractionEnabled.load())
        {
            featureUpdateCounter++;
            if (featureUpdateCounter >= featureUpdateInterval)
            {
                extractAndStoreFeatures();
                featureUpdateCounter = 0;
            }
        }
    }
}

void SpectrumAnalyzer::performFFT(const juce::AudioBuffer<float>& buffer, std::vector<float>& spectrumData)
{
    std::lock_guard<std::mutex> lock(spectrumMutex);
    
    // Copy data to FFT buffer
    std::vector<float> fftData(FFT_SIZE * 2, 0.0f);
    
    // Copy audio data to real part of FFT buffer
    for (int i = 0; i < FFT_SIZE; ++i)
    {
        fftData[i] = buffer.getSample(0, i);
    }
    
    // Apply Hann window
    applyHannWindow(fftData);
    
    // Perform FFT
    fft.performFrequencyOnlyForwardTransform(fftData.data());
    
    // Convert to magnitude spectrum
    const int spectrumSize = FFT_SIZE / 2;
    for (int i = 0; i < spectrumSize; ++i)
    {
        const float magnitude = fftData[i];
        
        // Convert to dB with floor to prevent log(0)
        const float magnitudeDB = magnitude > 0.0f ? 
            juce::Decibels::gainToDecibels(magnitude) : 
            -120.0f; // -120dB floor
        
        spectrumData[i] = magnitudeDB;
    }
}

void SpectrumAnalyzer::applyHannWindow(std::vector<float>& data)
{
    // Apply Hann window manually
    for (int i = 0; i < FFT_SIZE; ++i)
    {
        const float windowValue = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * i / (FFT_SIZE - 1)));
        data[i] *= windowValue;
    }
}

void SpectrumAnalyzer::updatePeakHold(std::vector<float>& spectrum, std::vector<float>& peakHold)
{
    for (size_t i = 0; i < spectrum.size(); ++i)
    {
        if (spectrum[i] > peakHold[i])
        {
            // New peak detected
            peakHold[i] = spectrum[i];
            
            // Reset timer for this bin
            if (i < inputPeakTimer.size())
                inputPeakTimer[i] = PEAK_HOLD_TIME_SECONDS;
            if (i < outputPeakTimer.size())
                outputPeakTimer[i] = PEAK_HOLD_TIME_SECONDS;
        }
        else
        {
            // Decay peak hold
            auto& timer = (peakHold.data() == inputPeakHold.data()) ? inputPeakTimer : outputPeakTimer;
            
            if (i < timer.size())
            {
                timer[i] -= peakDecayRate;
                if (timer[i] <= 0.0f)
                {
                    // Peak hold time expired, start decaying
                    peakHold[i] = juce::jmax(peakHold[i] - 0.5f, spectrum[i]); // 0.5dB/update decay
                    timer[i] = 0.0f;
                }
            }
        }
    }
}

std::vector<float> SpectrumAnalyzer::getInputSpectrum() const
{
    std::lock_guard<std::mutex> lock(spectrumMutex);
    return inputPeakHold; // Return peak hold data for better visualization
}

std::vector<float> SpectrumAnalyzer::getOutputSpectrum() const
{
    std::lock_guard<std::mutex> lock(spectrumMutex);
    return outputPeakHold; // Return peak hold data for better visualization
}

// VTR3 Feature extraction methods
FeatureExtractionResult SpectrumAnalyzer::extractFeaturesWithResult(const std::vector<float>& audioData, double sampleRate)
{
    FeatureExtractionResult result;
    
    // Check if feature extractor is available
    if (!featureExtractorBase || !featureExtractorBase->isReady())
    {
        result.success = false;
        result.errorMessage = "Feature extractor not initialized or not ready";
        result.features = std::vector<float>(TOTAL_FEATURES, 0.0f);
        return result;
    }
    
    // Try to extract features
    result.features = featureExtractorBase->extractFeatures(audioData, sampleRate);
    
    // Validate the features
    if (!areValidFeatures(result.features))
    {
        result.success = false;
        result.errorMessage = "Invalid features returned (all zeros or wrong size)";
        return result;
    }
    
    result.success = true;
    return result;
}

std::vector<float> SpectrumAnalyzer::extractFeatures(const std::vector<float>& audioData, double sampleRate)
{
    // IMPORTANT: Features must be returned in this exact order to match VTR model training:
    // Index 0: spectral_centroid
    // Index 1: spectral_bandwidth
    // Index 2: spectral_rolloff
    // Index 3-15: mfcc_1 through mfcc_13 (13 coefficients)
    // Index 16: rms_energy
    // Total: 17 features
    
    // Use the new FeatureExtractorBase system
    if (featureExtractorBase && featureExtractorBase->isReady())
    {
        DBG("SpectrumAnalyzer: Using " << featureExtractorBase->getImplementationName() << " backend");
        return featureExtractorBase->extractFeatures(audioData, sampleRate);
    }
    
    // NO FALLBACK! If Python feature extraction is not available, return zeros
    // The C++ implementation should never be used as it doesn't match the training data
    DBG("WARNING: No feature extractor available! Returning zeros.");
    std::vector<float> features(TOTAL_FEATURES, 0.0f);
    return features;
    
    // REMOVED: The entire JUCE-based fallback implementation below
    #if 0
    // Fall back to JUCE-based implementation
    std::vector<float> features(TOTAL_FEATURES);
    
    // Frame-by-frame processing like librosa
    const int hopLength = 512;  // librosa default
    const int frameSize = FFT_SIZE;
    
    // Calculate number of frames
    int numFrames = 0;
    if (audioData.size() >= frameSize)
    {
        numFrames = (audioData.size() - frameSize) / hopLength + 1;
    }
    
    if (numFrames == 0)
    {
        // Not enough data, return zeros
        std::fill(features.begin(), features.end(), 0.0f);
        return features;
    }
    
    // Collect features from all frames
    std::vector<float> allSpectralCentroids;
    std::vector<float> allSpectralBandwidths;
    std::vector<float> allSpectralRolloffs;
    std::vector<float> allRMSValues;
    std::vector<std::vector<float>> allMFCCFrames;
    
    for (int frameIdx = 0; frameIdx < numFrames; ++frameIdx)
    {
        int startIdx = frameIdx * hopLength;
        
        // Extract frame
        std::vector<float> frame(frameSize, 0.0f);
        for (int i = 0; i < frameSize && (startIdx + i) < audioData.size(); ++i)
        {
            frame[i] = audioData[startIdx + i];
        }
        
        // Calculate RMS for this frame
        float frameRMS = extractRMSEnergy(frame);
        allRMSValues.push_back(frameRMS);
        
        // Compute magnitude spectrum for this frame (librosa uses magnitude, not power)
        std::vector<float> magnitudeSpectrum = computeMagnitudeSpectrum(frame);
        
        // Extract spectral features for this frame
        float centroid = extractSpectralCentroid(magnitudeSpectrum, sampleRate);
        float bandwidth = extractSpectralBandwidth(magnitudeSpectrum, sampleRate);
        float rolloff = extractSpectralRolloff(magnitudeSpectrum, sampleRate);
        
        allSpectralCentroids.push_back(centroid);
        allSpectralBandwidths.push_back(bandwidth);
        allSpectralRolloffs.push_back(rolloff);
        
        // Extract MFCC for this frame using internal implementation
        // Note: MFCC still uses power spectrum for mel filterbank energy calculation
        std::vector<float> powerSpectrum = computePowerSpectrum(frame);
        std::vector<float> mfccFrame = extractMFCC(powerSpectrum, sampleRate);
        allMFCCFrames.push_back(mfccFrame);
    }
    
    // Features must be in the order expected by the VTR model:
    // [spectral_centroid, spectral_bandwidth, spectral_rolloff, mfcc_1...mfcc_13, rms_energy]
    
    // Average spectral centroid across all frames (index 0)
    float avgCentroid = 0.0f;
    for (float centroid : allSpectralCentroids)
    {
        avgCentroid += centroid;
    }
    avgCentroid /= allSpectralCentroids.size();
    features[0] = avgCentroid;
    
    // Average spectral bandwidth across all frames (index 1)
    float avgBandwidth = 0.0f;
    for (float bandwidth : allSpectralBandwidths)
    {
        avgBandwidth += bandwidth;
    }
    avgBandwidth /= allSpectralBandwidths.size();
    features[1] = avgBandwidth;
    
    // Average spectral rolloff across all frames (index 2)
    float avgRolloff = 0.0f;
    for (float rolloff : allSpectralRolloffs)
    {
        avgRolloff += rolloff;
    }
    avgRolloff /= allSpectralRolloffs.size();
    features[2] = avgRolloff;
    
    // Average MFCC coefficients across all frames (indices 3-15)
    for (int mfccIdx = 0; mfccIdx < NUM_MFCC_COEFFS; ++mfccIdx)
    {
        float avgMFCC = 0.0f;
        for (const auto& mfccFrame : allMFCCFrames)
        {
            if (mfccIdx < mfccFrame.size())
            {
                avgMFCC += mfccFrame[mfccIdx];
            }
        }
        avgMFCC /= allMFCCFrames.size();
        features[3 + mfccIdx] = avgMFCC;
    }
    
    // Average RMS across all frames (index 16)
    float avgRMS = 0.0f;
    for (float rms : allRMSValues)
    {
        avgRMS += rms;
    }
    avgRMS /= allRMSValues.size();
    features[16] = avgRMS;
    
    return features;
    #endif
}

std::vector<float> SpectrumAnalyzer::extractMFCC(const std::vector<float>& powerSpectrum, double sampleRate)
{
    // LibXtract backend is no longer used - removed
    
    
    // Default to JUCE-based implementation
    // Compute mel filterbank energies
    std::vector<float> melEnergies = computeMelFilterbank(powerSpectrum, sampleRate);
    
    // Apply log to mel energies
    for (auto& energy : melEnergies)
    {
        energy = std::log(std::max(energy, 1e-10f)); // Prevent log(0)
    }
    
    // Apply DCT to get MFCC coefficients
    return computeDCT(melEnergies);
}

float SpectrumAnalyzer::extractSpectralCentroid(const std::vector<float>& spectrum, double sampleRate)
{
    double weightedSum = 0.0;
    double totalMagnitude = 0.0;
    
    for (size_t i = 1; i < spectrum.size(); ++i) // Start from 1 to skip DC
    {
        // Convert bin index to frequency - librosa uses: freq = i * sr / n_fft
        // For spectrum size N, the FFT size is 2 * (N - 1)
        int fftSize = 2 * (spectrum.size() - 1);
        double frequency = (i * sampleRate) / fftSize;
        
        // Weight by magnitude and frequency (librosa uses magnitude, not power)
        double magnitude = spectrum[i];
        weightedSum += frequency * magnitude;
        totalMagnitude += magnitude;
    }
    
    // Return weighted average frequency
    return totalMagnitude > 0.0 ? static_cast<float>(weightedSum / totalMagnitude) : 0.0f;
}

float SpectrumAnalyzer::extractSpectralBandwidth(const std::vector<float>& spectrum, double sampleRate)
{
    // First calculate the spectral centroid
    double centroid = extractSpectralCentroid(spectrum, sampleRate);
    
    double weightedVariance = 0.0;
    double totalMagnitude = 0.0;
    
    for (size_t i = 1; i < spectrum.size(); ++i) // Start from 1 to skip DC
    {
        // Convert bin index to frequency - librosa uses: freq = i * sr / n_fft
        // For spectrum size N, the FFT size is 2 * (N - 1)
        int fftSize = 2 * (spectrum.size() - 1);
        double frequency = (i * sampleRate) / fftSize;
        
        // Calculate variance from centroid (librosa uses magnitude weighting)
        double magnitude = spectrum[i];
        double deviation = frequency - centroid;
        weightedVariance += deviation * deviation * magnitude;
        totalMagnitude += magnitude;
    }
    
    // Return square root of weighted variance (standard deviation)
    return totalMagnitude > 0.0 ? static_cast<float>(std::sqrt(weightedVariance / totalMagnitude)) : 0.0f;
}

float SpectrumAnalyzer::extractSpectralRolloff(const std::vector<float>& spectrum, double sampleRate)
{
    // Calculate total magnitude (librosa uses magnitude, not power)
    double totalMagnitude = 0.0;
    for (size_t i = 1; i < spectrum.size(); ++i) // Start from 1 to skip DC
    {
        totalMagnitude += spectrum[i];
    }
    
    if (totalMagnitude <= 0.0)
        return 0.0f;
    
    // Find frequency below which 85% of magnitude is concentrated
    double magnitudeThreshold = 0.85 * totalMagnitude;
    double cumulativeMagnitude = 0.0;
    
    for (size_t i = 1; i < spectrum.size(); ++i) // Start from 1 to skip DC
    {
        cumulativeMagnitude += spectrum[i];
        
        if (cumulativeMagnitude >= magnitudeThreshold)
        {
            // Convert bin index to frequency - librosa uses: freq = i * sr / n_fft
            // For spectrum size N, the FFT size is 2 * (N - 1)
            int fftSize = 2 * (spectrum.size() - 1);
            double frequency = (i * sampleRate) / fftSize;
            return static_cast<float>(frequency);
        }
    }
    
    // If we reach here, return the Nyquist frequency
    return static_cast<float>(sampleRate / 2.0);
}

float SpectrumAnalyzer::extractRMSEnergy(const std::vector<float>& audioData)
{
    double sumSquares = 0.0;
    
    for (float sample : audioData)
    {
        sumSquares += sample * sample;
    }
    
    float rms = std::sqrt(sumSquares / audioData.size());
    
    // Apply scaling factor to match training data
    // The model was trained with audio scaled down by ~0.028
    // This gives RMS values around 0.01 instead of 0.35
    const float RMS_SCALE_FACTOR = 0.028f;
    
    return rms * RMS_SCALE_FACTOR;
}

std::vector<float> SpectrumAnalyzer::computeMelFilterbank(const std::vector<float>& powerSpectrum, double sampleRate)
{
    std::vector<float> melEnergies(NUM_MEL_FILTERS, 0.0f);
    
    // Frequency range for mel filters - using librosa defaults
    double minFreq = FMIN;         // 0.0 Hz
    double maxFreq = FMAX;         // 22050.0 Hz (or sampleRate/2 if smaller)
    maxFreq = std::min(maxFreq, sampleRate / 2.0);
    
    // Convert to mel scale
    float minMel = melScale(minFreq);
    float maxMel = melScale(maxFreq);
    
    // Create mel filter bank - librosa uses NUM_MEL_FILTERS + 2 points
    // to define NUM_MEL_FILTERS triangular filters
    for (int m = 0; m < NUM_MEL_FILTERS; ++m)
    {
        // Calculate mel frequencies for this filter
        // librosa creates n_mels + 2 points to define n_mels triangular filters
        float leftMel = minMel + (m * (maxMel - minMel)) / (NUM_MEL_FILTERS + 1);
        float centerMel = minMel + ((m + 1) * (maxMel - minMel)) / (NUM_MEL_FILTERS + 1);
        float rightMel = minMel + ((m + 2) * (maxMel - minMel)) / (NUM_MEL_FILTERS + 1);
        
        // Convert back to linear frequency
        float leftFreq = invMelScale(leftMel);
        float centerFreq = invMelScale(centerMel);
        float rightFreq = invMelScale(rightMel);
        
        // Convert frequencies to bin indices - librosa uses: bin = freq * n_fft / sr
        // For power spectrum size N, the FFT size is 2 * (N - 1)
        int fftSize = 2 * (powerSpectrum.size() - 1);
        int leftBin = static_cast<int>((leftFreq * fftSize) / sampleRate);
        int centerBin = static_cast<int>((centerFreq * fftSize) / sampleRate);
        int rightBin = static_cast<int>((rightFreq * fftSize) / sampleRate);
        
        // Ensure bins are within bounds
        leftBin = std::max(0, std::min(leftBin, static_cast<int>(powerSpectrum.size()) - 1));
        centerBin = std::max(0, std::min(centerBin, static_cast<int>(powerSpectrum.size()) - 1));
        rightBin = std::max(0, std::min(rightBin, static_cast<int>(powerSpectrum.size()) - 1));
        
        // Apply triangular filter
        for (int i = leftBin; i <= rightBin; ++i)
        {
            float weight = 0.0f;
            
            if (i <= centerBin)
            {
                // Rising edge
                if (centerBin > leftBin)
                {
                    weight = static_cast<float>(i - leftBin) / (centerBin - leftBin);
                }
            }
            else
            {
                // Falling edge
                if (rightBin > centerBin)
                {
                    weight = static_cast<float>(rightBin - i) / (rightBin - centerBin);
                }
            }
            
            melEnergies[m] += weight * powerSpectrum[i];
        }
    }
    
    return melEnergies;
}

std::vector<float> SpectrumAnalyzer::computeDCT(const std::vector<float>& melEnergies)
{
    std::vector<float> dctCoeffs(NUM_MFCC_COEFFS, 0.0f);
    
    const int N = melEnergies.size();
    
    // librosa uses DCT type-II with 'ortho' normalization
    // scipy.fftpack.dct(x, type=2, norm='ortho')
    for (int k = 0; k < NUM_MFCC_COEFFS; ++k)
    {
        double sum = 0.0;
        
        for (int n = 0; n < N; ++n)
        {
            double angle = juce::MathConstants<double>::pi * k * (n + 0.5) / N;
            sum += melEnergies[n] * std::cos(angle);
        }
        
        // Apply orthogonal normalization (librosa default)
        float norm_factor;
        if (k == 0)
        {
            norm_factor = std::sqrt(1.0f / N);  // First coefficient
        }
        else
        {
            norm_factor = std::sqrt(2.0f / N);  // Other coefficients
        }
        
        dctCoeffs[k] = norm_factor * sum;
    }
    
    return dctCoeffs;
}

// Helper methods
float SpectrumAnalyzer::melScale(float frequency)
{
    return 2595.0f * std::log10(1.0f + frequency / 700.0f);
}

float SpectrumAnalyzer::invMelScale(float mel)
{
    return 700.0f * (std::pow(10.0f, mel / 2595.0f) - 1.0f);
}

std::vector<float> SpectrumAnalyzer::computePowerSpectrum(const std::vector<float>& audioData)
{
    // Ensure we have enough data for FFT
    std::vector<float> paddedData = audioData;
    paddedData.resize(FFT_SIZE, 0.0f);
    
    // Calculate Hann window sum for normalization (librosa compatibility)
    float windowSum = 0.0f;
    for (int i = 0; i < FFT_SIZE; ++i)
    {
        const float windowValue = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * i / (FFT_SIZE - 1)));
        windowSum += windowValue;
    }
    
    // Apply Hann window
    applyHannWindow(paddedData);
    
    // Prepare FFT data (real + imaginary)
    std::vector<float> fftData(FFT_SIZE * 2, 0.0f);
    
    // Copy real part
    for (int i = 0; i < FFT_SIZE; ++i)
    {
        fftData[i] = paddedData[i];
    }
    
    // Perform FFT
    fft.performFrequencyOnlyForwardTransform(fftData.data());
    
    // Convert to power spectrum (magnitude squared)
    // JUCE's performFrequencyOnlyForwardTransform returns magnitude values
    // For librosa compatibility, we need magnitude squared (power) with proper normalization
    std::vector<float> powerSpectrum(FFT_SIZE / 2 + 1);  // +1 for DC and Nyquist
    
    // Normalization factor for Hann window: 2 / windowSum (factor of 2 for one-sided spectrum)
    const float normalizationFactor = 2.0f / windowSum;
    
    for (int i = 0; i < FFT_SIZE / 2 + 1; ++i)
    {
        if (i < FFT_SIZE / 2)
        {
            float magnitude = fftData[i] * normalizationFactor;
            powerSpectrum[i] = magnitude * magnitude;  // magnitude^2 = power
        }
        else
        {
            powerSpectrum[i] = 0.0f;  // Nyquist bin
        }
    }
    
    return powerSpectrum;
}

std::vector<float> SpectrumAnalyzer::computeMagnitudeSpectrum(const std::vector<float>& audioData)
{
    // Ensure we have enough data for FFT
    std::vector<float> paddedData = audioData;
    paddedData.resize(FFT_SIZE, 0.0f);
    
    // Calculate Hann window sum for normalization (librosa compatibility)
    float windowSum = 0.0f;
    for (int i = 0; i < FFT_SIZE; ++i)
    {
        const float windowValue = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * i / (FFT_SIZE - 1)));
        windowSum += windowValue;
    }
    
    // Apply Hann window
    applyHannWindow(paddedData);
    
    // Prepare FFT data (real + imaginary)
    std::vector<float> fftData(FFT_SIZE * 2, 0.0f);
    
    // Copy real part
    for (int i = 0; i < FFT_SIZE; ++i)
    {
        fftData[i] = paddedData[i];
    }
    
    // Perform FFT
    fft.performFrequencyOnlyForwardTransform(fftData.data());
    
    // Convert to magnitude spectrum (NOT squared)
    // JUCE's performFrequencyOnlyForwardTransform returns magnitude values
    std::vector<float> magnitudeSpectrum(FFT_SIZE / 2 + 1);  // +1 for DC and Nyquist
    
    // Normalization factor for Hann window: 2 / windowSum (factor of 2 for one-sided spectrum)
    const float normalizationFactor = 2.0f / windowSum;
    
    for (int i = 0; i < FFT_SIZE / 2 + 1; ++i)
    {
        if (i < FFT_SIZE / 2)
        {
            magnitudeSpectrum[i] = fftData[i] * normalizationFactor;  // Just magnitude, not squared
        }
        else
        {
            magnitudeSpectrum[i] = 0.0f;  // Nyquist bin
        }
    }
    
    return magnitudeSpectrum;
}

// VTR3 Feature storage and management methods
void SpectrumAnalyzer::extractAndStoreFeatures()
{
    // Extract features from current audio buffer in FIFO
    std::vector<float> audioData(inputFifo.begin(), inputFifo.end());
    
    // Extract features
    std::vector<float> features = extractFeatures(audioData, sampleRate);
    
    // Store features thread-safely
    {
        std::lock_guard<std::mutex> lock(spectrumMutex);
        latestFeatures = std::move(features);
        newFeaturesAvailable.store(true);
    }
}

std::vector<float> SpectrumAnalyzer::getLatestFeatures() const
{
    std::lock_guard<std::mutex> lock(spectrumMutex);
    return latestFeatures;
}

bool SpectrumAnalyzer::hasNewFeatures() const
{
    return newFeaturesAvailable.load();
}

void SpectrumAnalyzer::enableFeatureExtraction(bool enable)
{
    featureExtractionEnabled.store(enable);
    if (enable)
    {
        // Initialize features storage
        std::lock_guard<std::mutex> lock(spectrumMutex);
        latestFeatures.resize(TOTAL_FEATURES, 0.0f);
        newFeaturesAvailable.store(false);
        featureUpdateCounter = 0;
    }
}

void SpectrumAnalyzer::setFeatureUpdateRate(float rateHz)
{
    featureUpdateRateHz = rateHz;
    // Calculate update interval based on rate
    // Assuming FFT updates at UPDATE_RATE_HZ (30Hz)
    featureUpdateInterval = static_cast<int>(UPDATE_RATE_HZ / rateHz);
    featureUpdateInterval = std::max(1, featureUpdateInterval); // At least every FFT
}

bool SpectrumAnalyzer::isFeatureExtractionAvailable() const
{
    return featureExtractorBase && featureExtractorBase->isReady();
}

bool SpectrumAnalyzer::areValidFeatures(const std::vector<float>& features)
{
    // Check if feature vector has correct size
    if (features.size() != TOTAL_FEATURES)
    {
        return false;
    }
    
    // Check if all features are zero (invalid)
    bool allZero = true;
    for (float feature : features)
    {
        if (feature != 0.0f)
        {
            allZero = false;
            break;
        }
    }
    
    return !allZero;
}

