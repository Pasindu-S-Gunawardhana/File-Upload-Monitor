# Contributing to File Upload Monitor

First off, thank you for considering contributing to File Upload Monitor! It's people like you that make this tool such a great utility.

## Code of Conduct

This project and everyone participating in it is governed by our Code of Conduct. By participating, you are expected to uphold this code.

## How Can I Contribute?

### Reporting Bugs

Before creating bug reports, please check the issue list as you might find out that you don't need to create one. When you are creating a bug report, please include as many details as possible:

* **Use a clear and descriptive title**
* **Describe the exact steps which reproduce the problem**
* **Provide specific examples to demonstrate the steps**
* **Describe the behavior you observed after following the steps**
* **Explain which behavior you expected to see instead and why**
* **Include screenshots and animated GIFs if possible**
* **Include your environment details:**
  - Windows version
  - Visual Studio / Compiler version
  - CMake version

### Suggesting Enhancements

Enhancement suggestions are tracked as GitHub issues. When creating an enhancement suggestion, please include:

* **Use a clear and descriptive title**
* **Provide a step-by-step description of the suggested enhancement**
* **Provide specific examples to demonstrate the steps**
* **Describe the current behavior and expected behavior**
* **Explain why this enhancement would be useful**

### Pull Requests

* Fill in the required template
* Follow the C code style guidelines
* Include appropriate test cases
* End all files with a newline
* Avoid platform-specific code when possible

## Code Style Guidelines

### Naming Conventions

```c
// Functions: lowercase with underscores
void monitor_network_connections();

// Variables: lowercase with underscores
int process_id;
char process_name[256];

// Constants: UPPERCASE with underscores
#define MAX_LOG_SIZE 4096
```

### Formatting

* Use 4 spaces for indentation (no tabs)
* Keep lines to a reasonable length (max 100 characters)
* Place opening braces on the same line

```c
// Good
void example_function(int param) {
    if (param > 0) {
        // Do something
    }
}

// Bad
void example_function(int param)
{
    if(param>0)
    {
        // Do something
    }
}
```

### Comments

* Use meaningful comments
* Explain the "why" not the "what"
* Use `//` for single-line comments
* Use `/* */` for multi-line comments

```c
// Correct
// Convert bytes to human-readable format
char* format_data_size(__int64 bytes);

// Avoid
// This function formats data size
char* format_data_size(__int64 bytes);
```

### Function Documentation

Include header comments for public functions:

```c
/**
 * Monitors network connections for file uploads
 *
 * @return TRUE if successful, FALSE otherwise
 */
BOOL MonitorNetworkConnections(void);
```

## Development Setup

1. **Fork the repository**
2. **Clone your fork:**
   ```bash
   git clone https://github.com/yourusername/FileUploadMonitor.git
   ```
3. **Create a feature branch:**
   ```bash
   git checkout -b feature/your-feature-name
   ```
4. **Make your changes**
5. **Test your changes thoroughly**
6. **Commit with clear messages:**
   ```bash
   git commit -m "Add specific feature: description"
   ```
7. **Push to your fork:**
   ```bash
   git push origin feature/your-feature-name
   ```
8. **Create a Pull Request**

## Commit Messages

* Use the present tense ("Add feature" not "Added feature")
* Use the imperative mood ("Move cursor to..." not "Moves cursor to...")
* Limit the first line to 72 characters or less
* Reference issues and pull requests liberally after the first line

## Testing

Before submitting a PR:

1. **Compile with no warnings:** `cmake --build . --config Release`
2. **Test all three modes:**
   - Q1: Basic monitoring
   - Q2: File logging
   - Q3: Service installation and operation
3. **Run on a clean Windows system if possible**
4. **Document any new functionality**

## Documentation

* Update README.md if adding new features
* Add comments to complex code sections
* Update ARCHITECTURE.md if changing the design
* Keep documentation in sync with code changes

## Recognition

Contributors will be recognized in:
* CONTRIBUTORS.md file
* GitHub contributors page
* Release notes for significant contributions

## Questions?

Feel free to open an issue labeled as a question, and we'll do our best to answer it!

Thank you for contributing! 🎉
