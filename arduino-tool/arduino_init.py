#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Arduino CLI Automation Tool

Features:
- Auto-download and install Arduino CLI
- Manage board installation and configuration
- Manage library installation
- Compile and upload Arduino sketches
- Serial port detection and management
- Error message parsing

Usage:
    python arduino_init.py --setup                    # Setup environment
    python arduino_init.py --board uno --compile ./sketch    # Compile
    python arduino_init.py --board uno --port COM3 --upload ./sketch   # Upload
    python arduino_init.py --list-ports               # List ports
    python arduino_init.py --list-boards              # List installed boards
"""

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path
from typing import Optional, List, Dict, Tuple

try:
    import serial.tools.list_ports
    HAS_PYSERIAL = True
except ImportError:
    HAS_PYSERIAL = False


# Configuration paths
SCRIPT_DIR = Path(__file__).parent.resolve()
CONFIG_FILE = SCRIPT_DIR / "boards_config.json"
DEFAULT_INSTALL_DIR = SCRIPT_DIR / "arduino-cli"
CLI_EXE = DEFAULT_INSTALL_DIR / "arduino-cli.exe"

# Arduino CLI download URL
ARDUINO_CLI_URL = "https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Windows_64bit.zip"


class ArduinoError(Exception):
    """Arduino tool exception"""
    pass


class ArduinoInit:
    """Arduino CLI Automation Tool"""

    def __init__(self, install_dir: Optional[Path] = None, cli_path: Optional[Path] = None):
        """
        Initialize Arduino tool

        Args:
            install_dir: Arduino CLI installation directory
            cli_path: Arduino CLI executable path
        """
        self.install_dir = install_dir or DEFAULT_INSTALL_DIR
        self.cli_path = cli_path or CLI_EXE

        # Load board configuration
        self.boards_config = self._load_boards_config()

        # Arduino directories
        self.user_dir = Path.home() / "Documents" / "Arduino"
        self.data_dir = Path.home() / "AppData" / "Local" / "Arduino15"
        self.downloads_dir = self.data_dir / "staging"

    def _load_boards_config(self) -> Dict:
        """Load board configuration file"""
        if CONFIG_FILE.exists():
            with open(CONFIG_FILE, 'r', encoding='utf-8') as f:
                return json.load(f)
        return {"boards": {}, "common_libs": []}

    def _run_command(self, args: List[str], capture_output: bool = True,
                     check: bool = True) -> Tuple[int, str, str]:
        """
        Run command

        Args:
            args: Command argument list
            capture_output: Whether to capture output
            check: Whether to check return code

        Returns:
            (returncode, stdout, stderr)
        """
        cmd = [str(self.cli_path)] + args
        try:
            result = subprocess.run(
                cmd,
                capture_output=capture_output,
                text=True,
                shell=True if sys.platform == 'win32' else False
            )
            if check and result.returncode != 0:
                raise ArduinoError(f"Command failed: {' '.join(cmd)}\n{result.stderr}")
            return result.returncode, result.stdout, result.stderr
        except FileNotFoundError:
            raise ArduinoError(f"arduino-cli not found: {self.cli_path}")

    def _ensure_cli_exists(self):
        """Ensure CLI exists"""
        if not self.cli_path.exists():
            raise ArduinoError(
                f"Arduino CLI not found: {self.cli_path}\n"
                f"Please run: python arduino_init.py --setup"
            )

    # ========== Environment Setup ==========

    def download_and_install_cli(self, url: str = ARDUINO_CLI_URL) -> bool:
        """
        Download and install Arduino CLI

        Args:
            url: CLI download URL

        Returns:
            Whether successful
        """
        print(f"[INFO] Downloading Arduino CLI...")

        try:
            # Ensure directory exists
            self.install_dir.mkdir(parents=True, exist_ok=True)

            # Download file
            zip_path = self.install_dir / "arduino-cli.zip"
            urllib.request.urlretrieve(url, zip_path)
            print(f"   Downloaded: {zip_path}")

            # Extract
            print(f"[INFO] Extracting...")
            with zipfile.ZipFile(zip_path, 'r') as zip_ref:
                zip_ref.extractall(self.install_dir)

            # Remove zip file
            zip_path.unlink()

            # Verify
            if self.cli_path.exists():
                print(f"[OK] Arduino CLI installed: {self.cli_path}")
                return True
            else:
                raise ArduinoError("arduino-cli.exe not found after extraction")

        except Exception as e:
            raise ArduinoError(f"Failed to download Arduino CLI: {e}")

    def add_to_path_windows(self) -> bool:
        """
        Add CLI directory to system PATH (Windows)

        Returns:
            Whether successful
        """
        import winreg

        cli_dir = str(self.install_dir)
        try:
            # Open registry
            key = winreg.OpenKey(
                winreg.HKEY_CURRENT_USER,
                r"Environment",
                0,
                winreg.KEY_READ | winreg.KEY_WRITE
            )

            # Get current PATH
            try:
                current_path, _ = winreg.QueryValueEx(key, "Path")
            except FileNotFoundError:
                current_path = ""

            # Check if already added
            if cli_dir in current_path:
                print(f"[INFO] {cli_dir} already in PATH")
                return True

            # Add to PATH
            new_path = f"{current_path};{cli_dir}" if current_path else cli_dir
            winreg.SetValueEx(key, "Path", 0, winreg.REG_EXPAND_SZ, new_path)
            winreg.CloseKey(key)

            # Refresh environment variable (current process)
            os.environ["PATH"] = new_path

            print(f"[OK] Added {cli_dir} to PATH")
            print("[INFO] Please restart terminal or re-login for changes to take effect")
            return True

        except PermissionError:
            print("[ERROR] Administrator permission required to modify system PATH")
            print(f"   Please manually add the following to your system PATH:")
            print(f"   {cli_dir}")
            return False
        except Exception as e:
            raise ArduinoError(f"Failed to add PATH: {e}")

    def init_config(self):
        """Initialize Arduino CLI configuration"""
        self._ensure_cli_exists()

        # Ensure directories exist
        self.install_dir.mkdir(parents=True, exist_ok=True)
        self.data_dir.mkdir(parents=True, exist_ok=True)

        # Create configuration
        config_content = f"""board_manager:
  additional_urls: []

directories:
  user: {self.user_dir}
  data: {self.data_dir}
  downloads: {self.downloads_dir}

"""

        config_file = self.data_dir / "arduino-cli.yaml"
        with open(config_file, 'w', encoding='utf-8') as f:
            f.write(config_content)

        print(f"[OK] Configuration created: {config_file}")

    def setup(self, auto_add_path: bool = True) -> bool:
        """
        Complete environment setup

        Args:
            auto_add_path: Whether to automatically add to PATH

        Returns:
            Whether successful
        """
        print("[INFO] Setting up Arduino compilation environment...\n")

        try:
            # Download CLI
            if not self.cli_path.exists():
                self.download_and_install_cli()
            else:
                print(f"[INFO] Arduino CLI already exists: {self.cli_path}")

            # Initialize configuration
            self.init_config()

            # Update indices
            print(f"\n[INFO] Updating board index...")
            self.update_core_index()

            print(f"[INFO] Updating library index...")
            self.update_lib_index()

            # Add to PATH
            if auto_add_path:
                self.add_to_path_windows()

            print(f"\n[OK] Setup complete!")
            return True

        except ArduinoError as e:
            print(f"[ERROR] Setup failed: {e}")
            return False

    # ========== Board Management ==========

    def update_core_index(self):
        """Update board index"""
        self._ensure_cli_exists()
        print(f"   Updating board index...")
        code, stdout, stderr = self._run_command(["core", "update-index"])
        if code == 0:
            print(f"   [OK] Board index updated")
        return code == 0

    def install_board(self, board_fqbn: str, additional_urls: Optional[List[str]] = None) -> bool:
        """
        Install board

        Args:
            board_fqbn: Board fully qualified name (e.g., arduino:avr:uno)
            additional_urls: Additional board manager URLs

        Returns:
            Whether successful
        """
        self._ensure_cli_exists()

        # If additional URLs, update config first
        if additional_urls:
            self._add_board_urls(additional_urls)
            self.update_core_index()

        print(f"   Installing board: {board_fqbn}")
        code, stdout, stderr = self._run_command(["core", "install", board_fqbn])

        if code == 0:
            print(f"   [OK] {board_fqbn} installed")
        else:
            print(f"   [ERROR] Install failed: {stderr}")
        return code == 0

    def _add_board_urls(self, urls: List[str]):
        """Add board manager URLs"""
        import winreg

        config_file = self.data_dir / "arduino-cli.yaml"

        # Read existing config
        if config_file.exists():
            with open(config_file, 'r', encoding='utf-8') as f:
                content = f.read()
        else:
            content = "board_manager:\n  additional_urls: []\n"

        # Update URLs
        urls_str = '\n  - '.join([''] + urls) if urls else ''
        new_content = re.sub(
            r'additional_urls:\s*(\[[^\]]*\])',
            f'additional_urls:{urls_str}',
            content
        )

        with open(config_file, 'w', encoding='utf-8') as f:
            f.write(new_content)

    def list_installed_boards(self) -> List[Dict]:
        """List installed boards"""
        self._ensure_cli_exists()
        code, stdout, stderr = self._run_command(["core", "installed"])

        if code == 0 and stdout.strip():
            # Parse output
            boards = []
            for line in stdout.strip().split('\n'):
                parts = line.split()
                if len(parts) >= 2:
                    boards.append({
                        "id": parts[0],
                        "version": parts[1] if len(parts) > 1 else "unknown"
                    })
            return boards
        return []

    def search_boards(self, query: str) -> List[Dict]:
        """Search available boards"""
        self._ensure_cli_exists()
        code, stdout, stderr = self._run_command(["core", "search", query])

        if code == 0 and stdout.strip():
            try:
                return json.loads(stdout)
            except json.JSONDecodeError:
                pass
        return []

    # ========== Library Management ==========

    def update_lib_index(self):
        """Update library index"""
        self._ensure_cli_exists()
        print(f"   Updating library index...")
        code, stdout, stderr = self._run_command(["lib", "update-index"])
        if code == 0:
            print(f"   [OK] Library index updated")
        return code == 0

    def install_lib(self, lib_name: str, version: Optional[str] = None) -> bool:
        """
        Install library

        Args:
            lib_name: Library name
            version: Specific version (optional)

        Returns:
            Whether successful
        """
        self._ensure_cli_exists()

        args = ["lib", "install", lib_name]
        if version:
            args.append(f"@{version}")

        print(f"   Installing library: {lib_name}")
        code, stdout, stderr = self._run_command(args)

        if code == 0:
            print(f"   [OK] {lib_name} installed")
        else:
            print(f"   [ERROR] Install failed: {stderr}")
        return code == 0

    def install_lib_from_path(self, lib_path: str) -> bool:
        """Install library from local path"""
        self._ensure_cli_exists()
        print(f"   Installing library from: {lib_path}")
        code, stdout, stderr = self._run_command(["lib", "install", "--library-path", lib_path])
        return code == 0

    def list_installed_libs(self) -> List[Dict]:
        """List installed libraries"""
        self._ensure_cli_exists()
        code, stdout, stderr = self._run_command(["lib", "installed"])

        if code == 0 and stdout.strip():
            try:
                return json.loads(stdout)
            except json.JSONDecodeError:
                pass
        return []

    # ========== Compile & Upload ==========

    def compile(self, sketch_path: str, board_fqbn: str,
                verbose: bool = False, build_path: Optional[str] = None) -> Tuple[bool, str]:
        """
        Compile sketch

        Args:
            sketch_path: Sketch file or directory path
            board_fqbn: Board fully qualified name
            verbose: Verbose output
            build_path: Build output directory

        Returns:
            (success, output)
        """
        self._ensure_cli_exists()

        print(f"[INFO] Compiling: {sketch_path}")
        print(f"   Board: {board_fqbn}")

        args = ["compile", "-b", board_fqbn, sketch_path]

        if verbose:
            args.append("--verbose")
        if build_path:
            args.extend(["--build-path", build_path])

        code, stdout, stderr = self._run_command(args, check=False)

        if code == 0:
            print(f"[OK] Compilation successful!")
            return True, stdout
        else:
            print(f"[ERROR] Compilation failed")
            return False, stderr

    def upload(self, sketch_path: str, board_fqbn: str, port: str,
               verbose: bool = False) -> Tuple[bool, str]:
        """
        Upload sketch to board

        Args:
            sketch_path: Sketch file or directory path
            board_fqbn: Board fully qualified name
            port: Serial port
            verbose: Verbose output

        Returns:
            (success, output)
        """
        self._ensure_cli_exists()

        print(f"[INFO] Uploading: {sketch_path}")
        print(f"   Board: {board_fqbn}")
        print(f"   Port: {port}")

        args = [
            "compile", "-b", board_fqbn,
            "--upload", "--port", port,
            sketch_path
        ]

        if verbose:
            args.append("--verbose")

        code, stdout, stderr = self._run_command(args, check=False)

        if code == 0:
            print(f"[OK] Upload successful!")
            return True, stdout
        else:
            print(f"[ERROR] Upload failed")
            return False, stderr

    def compile_and_upload(self, sketch_path: str, board_fqbn: str, port: str,
                           verbose: bool = False) -> Tuple[bool, str]:
        """Compile and upload"""
        return self.upload(sketch_path, board_fqbn, port, verbose)

    # ========== Port Management ==========

    def list_ports(self) -> List[Dict]:
        """
        List available ports

        Returns:
            List of port information
        """
        if not HAS_PYSERIAL:
            print("[WARNING] pyserial not installed, cannot list ports")
            print("   Please run: pip install pyserial")
            return []

        ports = serial.tools.list_ports.comports()
        result = []
        for port in ports:
            result.append({
                "port": port.device,
                "description": port.description,
                "hwid": port.hwid
            })
        return result

    def print_ports(self):
        """Print available ports"""
        ports = self.list_ports()

        if not ports:
            print("No available ports found")
            return

        print("\nAvailable ports:")
        print("-" * 60)
        for p in ports:
            print(f"  {p['port']}: {p['description']}")
        print("-" * 60)

    def detect_port_for_board(self, board_fqbn: str) -> Optional[str]:
        """
        Try to detect port for specified board

        Args:
            board_fqbn: Board fully qualified name

        Returns:
            Detected port or None
        """
        ports = self.list_ports()

        if not ports:
            return None

        # Common board serial description keywords
        board_keywords = {
            "arduino": ["arduino", "ch340", "ch341", "usb serial"],
            "esp8266": ["cp2102", "cp210x", "usb to uart", "esp8266"],
            "esp32": ["cp210x", "usb to uart", "esp32", "silicon labs"],
            "teensy": ["teensy"]
        }

        # Determine keywords from FQBN
        keywords = []
        for key, words in board_keywords.items():
            if key in board_fqbn.lower():
                keywords.extend(words)

        if not keywords:
            # Default to first port
            return ports[0]['port'] if ports else None

        # Find matching port
        for p in ports:
            desc_lower = p['description'].lower()
            for keyword in keywords:
                if keyword.lower() in desc_lower:
                    return p['port']

        # No match, return first port
        return ports[0]['port'] if ports else None

    # ========== Error Parsing ==========

    def parse_compile_errors(self, output: str) -> List[Dict]:
        """
        Parse compile errors

        Args:
            output: Compile output

        Returns:
            List of errors, each with (file, line, column, message)
        """
        errors = []

        # Arduino compile error format:
        # sketch\MySketch.ino:10:3: error: ...
        error_pattern = r"([^:]+):(\d+):(\d+):\s*(?:error|warning):\s*(.+)"
        warning_pattern = r"([^:]+):(\d+):(\d+):\s*warning:\s*(.+)"

        for line in output.split('\n'):
            # Match errors
            match = re.search(error_pattern, line)
            if match:
                errors.append({
                    "type": "error",
                    "file": match.group(1),
                    "line": int(match.group(2)),
                    "column": int(match.group(3)),
                    "message": match.group(4).strip()
                })
                continue

            # Match warnings
            match = re.search(warning_pattern, line)
            if match:
                errors.append({
                    "type": "warning",
                    "file": match.group(1),
                    "line": int(match.group(2)),
                    "column": int(match.group(3)),
                    "message": match.group(4).strip()
                })

        return errors

    def print_errors(self, output: str, show_warnings: bool = False):
        """
        Print formatted error messages

        Args:
            output: Compile output
            show_warnings: Whether to show warnings
        """
        errors = self.parse_compile_errors(output)

        if not errors:
            return

        print("\n" + "=" * 60)
        print("Compilation issues:")
        print("=" * 60)

        for i, err in enumerate(errors, 1):
            if err['type'] == 'warning' and not show_warnings:
                continue

            icon = "[ERROR]" if err['type'] == 'error' else "[WARN]"
            print(f"{i}. {icon} {err['file']}:{err['line']}:{err['column']}")
            print(f"   {err['message']}")
            print()

    # ========== Utility Functions ==========

    def get_board_info(self, board_id: str) -> Optional[Dict]:
        """Get board information"""
        return self.boards_config.get("boards", {}).get(board_id)

    def list_supported_boards(self) -> List[str]:
        """List all boards supported by configuration"""
        return list(self.boards_config.get("boards", {}).keys())


def main():
    """Main function"""
    parser = argparse.ArgumentParser(
        description="Arduino CLI Automation Tool",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Setup environment
  python arduino_init.py --setup

  # List available ports
  python arduino_init.py --list-ports

  # List installed boards
  python arduino_init.py --list-boards

  # Compile sketch
  python arduino_init.py --board uno --compile ./sketch

  # Compile and upload
  python arduino_init.py --board uno --port COM3 --upload ./sketch

  # Verbose mode
  python arduino_init.py --board uno --compile ./sketch --verbose
        """
    )

    # Basic options
    parser.add_argument("--setup", action="store_true",
                        help="Setup Arduino compilation environment")
    parser.add_argument("--cli-path", type=str,
                        help="Arduino CLI executable path")
    parser.add_argument("--install-dir", type=str,
                        help="Arduino CLI installation directory")

    # Info options
    parser.add_argument("--list-ports", action="store_true",
                        help="List available ports")
    parser.add_argument("--list-boards", action="store_true",
                        help="List installed boards")
    parser.add_argument("--list-supported-boards", action="store_true",
                        help="List all boards supported by config")

    # Board options
    parser.add_argument("-b", "--board", type=str,
                        help="Board ID (e.g., uno, nano, esp8266)")
    parser.add_argument("--board-fqbn", type=str,
                        help="Board FQBN (e.g., arduino:avr:uno)")

    # Compile/upload options
    parser.add_argument("--compile", action="store_true",
                        help="Compile sketch")
    parser.add_argument("--upload", action="store_true",
                        help="Upload sketch to board")
    parser.add_argument("-p", "--port", type=str,
                        help="Serial port (e.g., COM3)")
    sketch_arg = parser.add_argument("sketch", nargs="?", type=str,
                                     help="Sketch path (optional)")

    # Other options
    parser.add_argument("-v", "--verbose", action="store_true",
                        help="Verbose output")
    parser.add_argument("--no-path", action="store_true",
                        help="Don't add to PATH during setup")
    parser.add_argument("--show-warnings", action="store_true",
                        help="Show compilation warnings")

    args = parser.parse_args()

    # Initialize tool
    cli_path = Path(args.cli_path) if args.cli_path else None
    install_dir = Path(args.install_dir) if args.install_dir else None
    arduino = ArduinoInit(install_dir=install_dir, cli_path=cli_path)

    # Setup environment
    if args.setup:
        success = arduino.setup(auto_add_path=not args.no_path)
        sys.exit(0 if success else 1)

    # List ports
    if args.list_ports:
        arduino.print_ports()
        sys.exit(0)

    # List installed boards
    if args.list_boards:
        arduino._ensure_cli_exists()
        boards = arduino.list_installed_boards()
        if boards:
            print("Installed boards:")
            for b in boards:
                print(f"  {b['id']} (v{b['version']})")
        else:
            print("No boards installed")
        sys.exit(0)

    # List supported boards
    if args.list_supported_boards:
        print("Supported boards:")
        for board_id in arduino.list_supported_boards():
            info = arduino.get_board_info(board_id)
            if info:
                print(f"  {board_id}: {info['name']} ({info['fqbn']})")
        sys.exit(0)

    # Compile
    if args.compile or args.upload:
        sketch_path = args.sketch
        if not sketch_path:
            # Try using current directory
            sketch_path = "."
        elif not os.path.exists(sketch_path):
            print(f"[ERROR] Sketch not found: {sketch_path}")
            sys.exit(1)

        # Determine board
        board_fqbn = None
        if args.board_fqbn:
            board_fqbn = args.board_fqbn
        elif args.board:
            board_info = arduino.get_board_info(args.board)
            if board_info:
                board_fqbn = board_info['fqbn']
            else:
                # Assume user input is FQBN
                board_fqbn = args.board
        else:
            print("[ERROR] Please specify board (--board or --board-fqbn)")
            sys.exit(1)

        # Determine port
        port = args.port
        if args.upload and not port:
            # Try auto-detect port
            port = arduino.detect_port_for_board(board_fqbn)
            if port:
                print(f"[INFO] Auto-detected port: {port}")
            else:
                print("[ERROR] Please specify port (--port)")
                sys.exit(1)

        # Execute compile/upload
        if args.compile and not args.upload:
            success, output = arduino.compile(sketch_path, board_fqbn, args.verbose)
            arduino.print_errors(output, args.show_warnings)
        elif args.upload:
            success, output = arduino.upload(sketch_path, board_fqbn, port, args.verbose)
            arduino.print_errors(output, args.show_warnings)
        else:
            # compile_and_upload
            success, output = arduino.compile_and_upload(sketch_path, board_fqbn, port, args.verbose)
            arduino.print_errors(output, args.show_warnings)

        sys.exit(0 if success else 1)

    # No arguments, show help
    parser.print_help()


if __name__ == "__main__":
    main()
