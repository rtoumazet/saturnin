//
// exceptions.h
// Saturnin
//
// Copyright (c) 2023 Renaud Toumazet
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// Declares the various exceptions used in Saturnin.

#pragma once

#include <stdexcept>
#include <string>

namespace saturnin::exception {

// Will be thrown when an error is detected in the cdrom module.
class CdromError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the configuration module.
class ConfigError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected and can't be rattached to any particular module.
class GenericError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the graphical user interface module.
class GuiError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the main module.
class MainError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the memory module.
class MemoryError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the SH2 module.
class Sh2Error : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the SCU module.
class ScuError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the VDP1 module.
class Vdp1Error : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the VDP2 module.
class Vdp2Error : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the OpenGL module.
class OpenglError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the SMPC module.
class SmpcError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the SCSP module.
class ScspError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the texture module.
class TextureError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected with an unimplemented feature.
class UnimplementedError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected in the log module.
class LogError : public std::runtime_error {
    using runtime_error::runtime_error;
};

// Will be thrown when an error is detected during tests.
class TestError : public std::runtime_error {
    using runtime_error::runtime_error;
};

} // namespace saturnin::exception
