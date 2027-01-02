/**
 ******************************************************************************
 * @file    AboutText.hpp
 * @brief   The About page: what the app is, and the notices its licences ask
 *          every copy to carry. Keep it in step with LICENSE and
 *          THIRD-PARTY-NOTICES.txt.
 ******************************************************************************
 */

#ifndef ABOUT_TEXT_HPP
#define ABOUT_TEXT_HPP

namespace Strings
{

inline constexpr const char* kAbout =
    "HikeAstray\n" BUILD_VERSION "\n\n"
    R"(For the UNA Watch.
Not made or endorsed by UNA Watch Ltd.

Copyright (c) 2026 David Garrett
Copyright (c) 2026 UNA Watch Ltd

MIT License, below.

MAP DATA

Roads, trails and water: (c) OpenStreetMap contributors, Open Database License: openstreetmap.org/copyright

Elevation: Terrain Tiles on AWS. Sources: github.com/tilezen/joerd

Also included, under the MIT License:

LVGL
Copyright (c) 2025 LVGL Kft

coreJSON
Copyright (C) 2020 Amazon.com, Inc. or its affiliates. All Rights Reserved.

printf
Copyright (c) 2014-2019 Marco Paland

MIT LICENSE

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.)"
    R"(

POPPINS FONTS

Copyright 2020 The Poppins Project Authors. SIL Open Font License 1.1: openfontlicense.org

TLSF ALLOCATOR

Copyright (c) 2006-2016, Matthew Conte. All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
- Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
- Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
- Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL MATTHEW CONTE BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.)";

} // namespace Strings

#endif // ABOUT_TEXT_HPP
