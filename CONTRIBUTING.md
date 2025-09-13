# Contributing to Quantum-Resistant Encryption Toolkit

Thank you for your interest in contributing to the Quantum-Resistant Encryption Toolkit! This document provides guidelines for contributing to the project.

## 🔒 Security-First Development

This is a **security-critical** project. All contributions must maintain the highest security standards.

### Security Requirements
- ✅ **No security vulnerabilities** - All code must be secure by design
- ✅ **Comprehensive testing** - All changes must include tests
- ✅ **Code review required** - All changes must be reviewed by maintainers
- ✅ **Documentation updates** - All changes must be documented

## 🚀 Getting Started

### Prerequisites
- C99 compatible compiler (GCC, Clang, MSVC)
- CMake 3.10 or higher
- Git
- liboqs library (see installation below)

### Development Setup
```bash
# Fork and clone the repository
git clone https://github.com/yourusername/quantum-resistant-encryption-toolkit.git
cd quantum-resistant-encryption-toolkit

# Install dependencies
./scripts/install_liboqs.sh

# Build the project
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..
make -j$(nproc)

# Run tests
make test
```

## 📝 Contribution Guidelines

### Code Style
- Follow the existing code style and conventions
- Use meaningful variable and function names
- Add comprehensive comments for complex logic
- Keep functions small and focused

### Security Guidelines
- **Never** use insecure functions (`strcpy`, `sprintf`, etc.)
- **Always** validate input parameters
- **Always** use constant-time operations for cryptographic code
- **Always** clear sensitive data after use
- **Always** use secure random number generation

### Testing Requirements
- All new features must include unit tests
- All bug fixes must include regression tests
- All tests must pass before submission
- Code coverage should not decrease

### Documentation
- Update relevant documentation for all changes
- Add examples for new features
- Update API documentation if needed
- Include security considerations in documentation

## 🐛 Bug Reports

### Before Reporting
1. Check if the issue has already been reported
2. Try to reproduce the issue with the latest version
3. Check if the issue is related to your environment

### Bug Report Template
```markdown
**Bug Description**
A clear description of the bug.

**Steps to Reproduce**
1. Go to '...'
2. Click on '....'
3. See error

**Expected Behavior**
What you expected to happen.

**Actual Behavior**
What actually happened.

**Environment**
- OS: [e.g., Ubuntu 20.04]
- Compiler: [e.g., GCC 9.3.0]
- Version: [e.g., v1.0.0]

**Additional Context**
Any other context about the problem.
```

## ✨ Feature Requests

### Before Requesting
1. Check if the feature has already been requested
2. Consider if the feature aligns with the project's goals
3. Think about the security implications

### Feature Request Template
```markdown
**Feature Description**
A clear description of the feature.

**Use Case**
Why is this feature needed?

**Proposed Solution**
How should this feature work?

**Alternatives Considered**
Other solutions you've considered.

**Security Considerations**
Any security implications to consider.
```

## 🔧 Pull Request Process

### Before Submitting
1. **Fork** the repository
2. **Create** a feature branch (`git checkout -b feature/amazing-feature`)
3. **Make** your changes
4. **Test** your changes thoroughly
5. **Update** documentation as needed
6. **Commit** your changes (`git commit -m 'Add amazing feature'`)
7. **Push** to your branch (`git push origin feature/amazing-feature`)
8. **Open** a Pull Request

### Pull Request Requirements
- ✅ **Clear description** of changes
- ✅ **All tests pass**
- ✅ **No security vulnerabilities**
- ✅ **Documentation updated**
- ✅ **Code follows style guidelines**
- ✅ **Security review completed**

### Review Process
1. **Automated checks** must pass
2. **Code review** by maintainers
3. **Security review** for security-critical changes
4. **Testing** on multiple platforms
5. **Approval** by at least one maintainer

## 🛡️ Security Contributions

### Security Issues
If you discover a security vulnerability, please **DO NOT** open a public issue. Instead:

1. **Email** security details to: security@pqc-toolkit.org
2. **Include** a detailed description
3. **Include** steps to reproduce
4. **Include** potential impact assessment

### Security Improvements
We welcome security improvements including:
- Enhanced input validation
- Improved side-channel resistance
- Better memory management
- Additional security tests
- Security documentation updates

## 📚 Development Resources

### Useful Commands
```bash
# Run all tests
make test

# Run specific test
./build/tests/test_secure_crypto

# Run benchmarks
make benchmark

# Check code style
clang-format -i src/*.c include/*.h

# Static analysis
cppcheck --enable=all src/
```

### Code Organization
```
src/
├── api.c              # Public API wrappers
├── secure_crypto.c    # Secure cryptographic implementations
├── rng.c              # Random number generation
├── security_hardening.c # Security hardening features
└── ultra_constrained.c # Ultra-constrained hardware support

include/
└── pqc.h              # Public API header

tests/
├── test_secure_crypto.c      # Core crypto tests
└── test_security_validation.c # Security validation tests
```

## 🏆 Recognition

Contributors will be recognized in:
- CONTRIBUTORS.md file
- Release notes
- Project documentation

## 📞 Getting Help

- **Issues**: [GitHub Issues](https://github.com/yourusername/quantum-resistant-encryption-toolkit/issues)
- **Discussions**: [GitHub Discussions](https://github.com/yourusername/quantum-resistant-encryption-toolkit/discussions)
- **Security**: security@pqc-toolkit.org

## 📄 License

By contributing, you agree that your contributions will be licensed under the MIT License.

---

Thank you for contributing to the Quantum-Resistant Encryption Toolkit! 🚀🔒
