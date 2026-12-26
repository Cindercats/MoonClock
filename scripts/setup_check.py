import os

required_dirs = [
    'docs',
    'planning',
    'simulator',
    'firmware/src',
    'firmware/include',
    'firmware/data',
    'firmware/test',
    'tests',
    'scripts'
]

required_files = [
    'README.MD',
    'planning/DEVELOPMENT_PLAN.md',
    'planning/DICTIONARY.md',
    'planning/REQUIREMENTS_AND_CLARIFICATIONS.md'
]

def check_project_structure():
    print("=== Moon Clock Project Workspace Check ===")
    missing_elements = 0
    
    # Check directories
    for directory in required_dirs:
        if os.path.exists(directory):
            print(f"[OK] Directory: {directory}")
        else:
            print(f"[MISSING] Directory: {directory}")
            missing_elements += 1
            
    # Check files
    for file in required_files:
        if os.path.exists(file):
            print(f"[OK] File: {file}")
        else:
            print(f"[MISSING] File: {file}")
            missing_elements += 1
            
    if missing_elements == 0:
        print("\nAll required folders and documentation files are present! Phase 1 structure verified.")
    else:
        print(f"\nCompleted with {missing_elements} missing item(s).")

if __name__ == '__main__':
    check_project_structure()
