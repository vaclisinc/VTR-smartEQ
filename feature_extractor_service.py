#!/usr/bin/env python3
"""
Feature Extractor Service for VTR Plugin
Runs as a separate process and communicates via IPC
"""

import sys
import os
import json
import time
import struct
import mmap
import numpy as np
import librosa
from multiprocessing import shared_memory
import socket
import threading
import signal
import logging

# Configure logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(levelname)s - %(message)s',
    handlers=[
        logging.FileHandler('/tmp/vtr_feature_extractor.log'),
        logging.StreamHandler(sys.stderr)
    ]
)
logger = logging.getLogger(__name__)

class FeatureExtractorService:
    def __init__(self, port=45678):
        self.port = port
        self.socket = None
        self.running = False
        self.shared_memories = {}  # Store references to shared memory blocks
        
    def extract_features_vector(self, audio_data, sr=44100):
        """Extract feature vector matching original VTR model"""
        try:
            y = np.array(audio_data, dtype=np.float32)
            
            if len(y) == 0:
                logger.error("Empty audio data")
                return [0.0] * 17
            
            # Extract features using librosa
            spectral_centroid = np.mean(librosa.feature.spectral_centroid(y=y, sr=sr))
            spectral_bandwidth = np.mean(librosa.feature.spectral_bandwidth(y=y, sr=sr))
            spectral_rolloff = np.mean(librosa.feature.spectral_rolloff(y=y, sr=sr))
            
            # MFCC features
            mfccs = librosa.feature.mfcc(y=y, sr=sr, n_mfcc=13)
            mfcc_means = [float(np.mean(mfccs[i])) for i in range(13)]
            
            # RMS energy
            rms_energy = np.mean(librosa.feature.rms(y=y))
            
            # Return in expected order
            features = [
                float(spectral_centroid), 
                float(spectral_bandwidth), 
                float(spectral_rolloff)
            ] + mfcc_means + [float(rms_energy)]
            
            return features
            
        except Exception as e:
            logger.error(f"Feature extraction error: {e}")
            return [0.0] * 17
    
    def handle_request(self, request):
        """Process incoming request and return response"""
        try:
            cmd = request.get('cmd')
            
            if cmd == 'ping':
                return {'status': 'ok', 'message': 'pong'}
                
            elif cmd == 'extract_features':
                # Get audio data from shared memory
                shm_name = request.get('shm_name')
                num_samples = request.get('num_samples')
                sample_rate = request.get('sample_rate', 44100)
                
                if shm_name and num_samples:
                    # Access shared memory
                    try:
                        shm = shared_memory.SharedMemory(name=shm_name)
                        # Read audio data as float32 array
                        audio_data = np.frombuffer(
                            shm.buf[:num_samples * 4], 
                            dtype=np.float32
                        )
                        
                        # Extract features
                        features = self.extract_features_vector(audio_data, sample_rate)
                        
                        # Close shared memory (don't unlink - client will do that)
                        shm.close()
                        
                        return {
                            'status': 'ok',
                            'features': features
                        }
                        
                    except Exception as e:
                        logger.error(f"Shared memory error: {e}")
                        return {'status': 'error', 'message': str(e)}
                        
                else:
                    # Fallback to direct data transfer (slower)
                    audio_data = request.get('audio_data', [])
                    sample_rate = request.get('sample_rate', 44100)
                    
                    features = self.extract_features_vector(audio_data, sample_rate)
                    return {
                        'status': 'ok',
                        'features': features
                    }
                    
            elif cmd == 'shutdown':
                self.running = False
                return {'status': 'ok', 'message': 'shutting down'}
                
            else:
                return {'status': 'error', 'message': f'Unknown command: {cmd}'}
                
        except Exception as e:
            logger.error(f"Request handling error: {e}")
            return {'status': 'error', 'message': str(e)}
    
    def run_server(self):
        """Run the IPC server"""
        self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        
        try:
            self.socket.bind(('localhost', self.port))
            self.socket.listen(1)
            self.running = True
            
            logger.info(f"Feature extractor service started on port {self.port}")
            
            while self.running:
                try:
                    # Accept connection with timeout
                    self.socket.settimeout(1.0)
                    try:
                        client, addr = self.socket.accept()
                    except socket.timeout:
                        continue
                        
                    # Handle client request
                    with client:
                        # Read message length (4 bytes)
                        length_data = client.recv(4)
                        if not length_data:
                            continue
                            
                        msg_length = struct.unpack('!I', length_data)[0]
                        
                        # Read message
                        msg_data = b''
                        while len(msg_data) < msg_length:
                            chunk = client.recv(min(msg_length - len(msg_data), 4096))
                            if not chunk:
                                break
                            msg_data += chunk
                        
                        # Process request
                        request = json.loads(msg_data.decode('utf-8'))
                        response = self.handle_request(request)
                        
                        # Send response
                        response_data = json.dumps(response).encode('utf-8')
                        client.sendall(struct.pack('!I', len(response_data)))
                        client.sendall(response_data)
                        
                except Exception as e:
                    logger.error(f"Server error: {e}")
                    
        finally:
            self.socket.close()
            logger.info("Feature extractor service stopped")
    
    def signal_handler(self, signum, frame):
        """Handle shutdown signals"""
        logger.info(f"Received signal {signum}, shutting down...")
        self.running = False

def main():
    """Main entry point"""
    # Parse command line arguments
    port = 45678
    if len(sys.argv) > 1:
        try:
            port = int(sys.argv[1])
        except ValueError:
            logger.error(f"Invalid port: {sys.argv[1]}")
            sys.exit(1)
    
    # Create and run service
    service = FeatureExtractorService(port)
    
    # Register signal handlers
    signal.signal(signal.SIGINT, service.signal_handler)
    signal.signal(signal.SIGTERM, service.signal_handler)
    
    # Run server
    try:
        service.run_server()
    except Exception as e:
        logger.error(f"Service error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()