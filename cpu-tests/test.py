#!/usr/bin/env python3
import os
import subprocess

def run_all_tests():
    """
    Automatically run all test cases
    Based on your Makefile structure: make ARCH=riscv32e-npc ALL=xxx run
    """
    # Get all .c file basenames from tests directory
    tests_dir = "tests"
    test_files = []
    
    for filename in os.listdir(tests_dir):
        if filename.endswith(".c"):
            test_name = filename[:-2]  # Remove .c extension
            test_files.append(test_name)
    
    print(f"Found {len(test_files)} test cases:")
    for test in sorted(test_files):
        print(f"  - {test}")
    
    # Run tests one by one
    for test_name in sorted(test_files):
        print(f"\n{'='*60}")
        print(f"Running test: {test_name}")
        print(f"{'='*60}")
        
        # Build command
        cmd = ["make", "ARCH=riscv32e-ysyxsoc", f"ALL={test_name}", "run"]
        
        try:
            # Execute command
            result = subprocess.run(
                cmd,
                check=True,
                capture_output=True,
                text=True
            )
            
            # Print output
            print(result.stdout)
            if result.stderr:
                print("STDERR:", result.stderr)
                
        except subprocess.CalledProcessError as e:
            print(f"Test {test_name} failed!")
            print("Output:", e.stdout)
            print("Error:", e.stderr)
            print("Return code:", e.returncode)
    
    print(f"\n{'='*60}")
    print("All tests completed!")

if __name__ == "__main__":
    # Ensure running in the correct directory
    if not os.path.exists("Makefile"):
        print("Error: Please run this script in the directory containing Makefile")
        exit(1)
    
    run_all_tests()
