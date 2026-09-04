#!/usr/bin/env python3
"""
Parse latency measurement logs and generate statistics.

Usage:
    python parse_latency_logs.py latency_log.txt
    
Expected log format:
    [TIMESTAMP_US] [SOURCE] Message text
    [0] [DETECTOR] Hit detected: ch=1 level=512
    [1] [AUDIO] Triggered sample playback
    [2] [AUDIO] First sample output
"""

import argparse
import re
from pathlib import Path
from collections import defaultdict


def parse_log_file(logfile):
    """Parse latency log and extract tap-to-audio delays."""
    
    measurements = []
    current_tap = None
    
    with open(logfile, 'r') as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            
            # Parse: [TIME_US] [SOURCE] Message
            match = re.match(r'\[(\d+)\]\s+\[([^\]]+)\]\s+(.+)', line)
            if not match:
                continue
            
            timestamp_us = int(match.group(1))
            source = match.group(2)
            message = match.group(3)
            
            if "Hit detected" in message or "DETECTOR" in source:
                # Start of new tap
                if current_tap:
                    # Previous tap complete; save if valid
                    if "audio_time" in current_tap:
                        latency_ms = (current_tap["audio_time"] - current_tap["detect_time"]) / 1000.0
                        measurements.append(latency_ms)
                
                current_tap = {
                    "detect_time": timestamp_us,
                    "detect_msg": message,
                }
            
            elif "First sample output" in message or ("AUDIO" in source and "First" in message):
                # Audio output detected
                if current_tap:
                    current_tap["audio_time"] = timestamp_us
        
        # Don't forget last tap
        if current_tap and "audio_time" in current_tap:
            latency_ms = (current_tap["audio_time"] - current_tap["detect_time"]) / 1000.0
            measurements.append(latency_ms)
    
    return measurements


def print_statistics(measurements):
    """Print latency statistics."""
    if not measurements:
        print("No measurements found in log.")
        return
    
    import statistics
    
    measurements_sorted = sorted(measurements)
    n = len(measurements)
    min_lat = min(measurements)
    max_lat = max(measurements)
    mean_lat = statistics.mean(measurements)
    std_lat = statistics.stdev(measurements) if n > 1 else 0.0
    median_lat = statistics.median(measurements)
    
    print(f"\nLatency Statistics ({n} taps):")
    print(f"  Min:       {min_lat:.2f} ms")
    print(f"  Max:       {max_lat:.2f} ms")
    print(f"  Mean:      {mean_lat:.2f} ms")
    print(f"  Median:    {median_lat:.2f} ms")
    print(f"  Std Dev:   {std_lat:.2f} ms")
    print(f"  Range:     {max_lat - min_lat:.2f} ms")
    
    # Percentiles
    p25_idx = max(0, n // 4)
    p75_idx = min(n - 1, 3 * n // 4)
    p90_idx = min(n - 1, int(0.9 * n))
    
    print(f"\n  25th percentile: {measurements_sorted[p25_idx]:.2f} ms")
    print(f"  75th percentile: {measurements_sorted[p75_idx]:.2f} ms")
    print(f"  90th percentile: {measurements_sorted[p90_idx]:.2f} ms")


def main():
    parser = argparse.ArgumentParser(description="Parse latency measurement logs")
    parser.add_argument("logfile", help="Log file to parse")
    
    args = parser.parse_args()
    
    if not Path(args.logfile).exists():
        print(f"Error: {args.logfile} not found.")
        return
    
    measurements = parse_log_file(args.logfile)
    print_statistics(measurements)


if __name__ == "__main__":
    main()
