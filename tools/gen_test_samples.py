#!/usr/bin/env python3
"""
Generate test samples for latency measurement.

Usage:
    python gen_test_samples.py --output firmware/test_samples/ --rates 22050 44100 --depths 8 16
"""

import argparse
import numpy as np
from scipy.io import wavfile
from pathlib import Path


def generate_kick_sample(sample_rate, duration):
    """Generate a synthetic kick drum sample (sine wave with exponential decay)."""
    t = np.arange(int(sample_rate * duration)) / sample_rate
    
    # Kick: 100 Hz sine with exponential decay
    freq = 100.0
    decay = 5.0  # seconds
    amplitude = 1.0 * np.exp(-decay * t)
    kick = amplitude * np.sin(2 * np.pi * freq * t)
    
    return kick


def generate_snare_sample(sample_rate, duration):
    """Generate a synthetic snare sample (filtered noise)."""
    t = np.arange(int(sample_rate * duration)) / sample_rate
    
    # Snare: band-limited noise with decay
    decay = 1.5  # seconds
    noise = np.random.randn(len(t))
    
    # Simple low-pass: moving average (crude but sufficient for test)
    window_size = sample_rate // 8000  # ~8 kHz cutoff
    filtered = np.convolve(noise, np.ones(window_size) / window_size, mode='same')
    
    # Apply exponential envelope
    amplitude = np.exp(-decay * t)
    snare = amplitude * filtered
    
    return snare


def save_sample_wav(filename, sample_data, sample_rate, bit_depth):
    """Save sample as WAV file."""
    # Normalize to [0, 2^bit_depth - 1] range
    max_val = 2 ** bit_depth - 1
    normalized = np.clip(sample_data, -1.0, 1.0)
    
    if bit_depth == 8:
        # 8-bit: unsigned, center at 128
        data = (normalized + 1.0) * 127.5
        data = np.uint8(data)
    else:  # 16-bit
        # 16-bit: signed
        data = normalized * 32767
        data = np.int16(data)
    
    wavfile.write(filename, sample_rate, data)
    print(f"  {filename} ({bit_depth}-bit, {sample_rate} Hz)")


def main():
    parser = argparse.ArgumentParser(description="Generate test samples for latency measurement")
    parser.add_argument("--output", default="firmware/test_samples", help="Output directory")
    parser.add_argument("--rates", type=int, nargs="+", default=[22050, 44100], help="Sample rates")
    parser.add_argument("--depths", type=int, nargs="+", default=[8, 16], help="Bit depths")
    parser.add_argument("--duration", type=float, default=0.2, help="Sample duration (seconds)")
    
    args = parser.parse_args()
    
    output_dir = Path(args.output)
    output_dir.mkdir(parents=True, exist_ok=True)
    
    print(f"Generating test samples in {output_dir}...")
    
    for sample_type, generator in [("kick", generate_kick_sample), ("snare", generate_snare_sample)]:
        print(f"\n{sample_type.upper()}:")
        for rate in args.rates:
            for depth in args.depths:
                sample_data = generator(rate, args.duration)
                filename = output_dir / f"{sample_type}_{rate}_{depth}bit.wav"
                save_sample_wav(filename, sample_data, rate, depth)
    
    print(f"\nDone. Generated {len(list(output_dir.glob('*.wav')))} samples.")


if __name__ == "__main__":
    main()
