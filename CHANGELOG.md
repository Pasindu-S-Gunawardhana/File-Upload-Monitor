# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2025-12-09

### Added

#### Q1 - Basic Monitor
- Application-level file upload monitoring
- Real-time detection of known upload applications
- Network connection tracking
- Console output logging
- Support for multiple browsers (Chrome, Firefox, Edge, IE)
- Email client monitoring (Outlook, Thunderbird)
- Messaging app detection (WhatsApp, Telegram, Slack, Discord)
- Cloud storage app monitoring (Dropbox, OneDrive, Google Drive)
- Remote IP and port tracking

#### Q2 - Enhanced Logging
- File-based logging system
- Thread-safe logging with mutex protection
- Structured log entries with detailed information
- Event statistics tracking
- Data size formatting (B, KB, MB, GB)
- Log level support (INFO, WARNING, ERROR, UPLOAD)
- Timestamp formatting (YYYY-MM-DD HH:MM:SS)
- Process and file information capture

#### Q3 - Windows Service
- Windows Service integration
- Auto-start on system reboot
- SERVICE_AUTO_START configuration
- Continuous background monitoring
- Service control handler for graceful shutdown
- Service installation/uninstallation utility
- Service status checking
- Start/stop/restart capabilities

### General Features
- Cross-platform Windows support (Windows 7+)
- IPv4 TCP connection monitoring
- Process identification and naming
- File path capture
- Data transfer size measurement
- No external dependencies (WinPcap/Npcap)
- Low system overhead (< 2% CPU)
- Modular architecture

### Documentation
- Comprehensive README.md
- Installation guide with multiple setup methods
- Usage guide with examples
- Architecture documentation
- Contributing guidelines
- Changelog

### Build System
- CMake support for cross-IDE builds
- Manual compilation scripts
- Windows build scripts
- Visual Studio integration

### Licensing
- MIT License for open-source distribution

## [Unreleased]

### Planned Features
- IPv6 support
- UDP monitoring
- Custom filter rules
- Log rotation and archival
- Database backend option
- Web dashboard for monitoring
- Alert notification system
- Export functionality (CSV, JSON)
- Multi-language support

---

## Version History

### Q1 Development (Phase 1)
- Initial monitoring engine
- Network connection detection
- Process identification

### Q2 Development (Phase 2)
- Logging module implementation
- Thread-safe file operations
- Enhanced event tracking

### Q3 Development (Phase 3)
- Windows service wrapper
- Service installer utility
- Auto-start configuration

---

For more information, see [README.md](README.md)
