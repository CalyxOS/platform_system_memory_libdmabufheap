/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "dmabuf_heap_test.h"

#include <fstream>
#include <string>

#define LOG_TAG "DmabufHeapTestUtils"
#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>

bool GetDmabufName(int fd, char* name) {
    std::string path = android::base::StrCat("/proc/self/fdinfo/", std::to_string(fd));
    std::ifstream fdinfo_file(path);

    if (!fdinfo_file) {
        PLOG(ERROR) << "Failed to open " << path;
        return false;
    }

    std::string line;
    const std::string prefix = "name:";
    while (std::getline(fdinfo_file, line)) {
        if (line.starts_with(prefix)) {
            std::string actual_name = line.substr(prefix.length());
            actual_name = android::base::Trim(actual_name);

            if (actual_name.length() >= DMA_BUF_NAME_LEN) {
                return false;
            }

            strlcpy(name, actual_name.c_str(), DMA_BUF_NAME_LEN);
            return true;
        }
    }

    return false;
}
