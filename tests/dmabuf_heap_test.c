/*
 *   Copyright 2020 Google, Inc
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 */

#include <BufferAllocator/BufferAllocatorWrapper.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <unistd.h>

#include "dmabuf_heap_test.h"

void libdmabufheaptest() {
    const size_t len = 1024 * 1024;
    int fd = -1, ret = 0;
    size_t i = 0;
    unsigned char* ptr = NULL;
    bool success = false;
    char name[DMA_BUF_NAME_LEN];
    const char* kDmabufTestName = "test-dmabuf";

    BufferAllocator* bufferAllocator = CreateDmabufHeapBufferAllocator();
    if (!bufferAllocator) {
        printf("unable to get allocator\n");
        return;
    }

    /*
     * Test the DmabufHeapAllocSystem() APIs.
     */
    fd = DmabufHeapAllocSystem2(bufferAllocator, true /* cpu_access */, len, 0);
    if (fd < 0) {
        printf("DmabufHeapAllocSystem2() failed: %d cpu_access: true\n", fd);
        goto free_allocator;
    }

    if (!GetDmabufName(fd, name)) {
        printf("Failed to retrieve dmabuf name\n");
        goto close_fd;
    }

    if (strcmp(name, kDmabufSystemHeapName)) {
        printf("DmabufHeapAllocSystem2() did not name the dmabuf %s as expected %s\n", name,
               kDmabufSystemHeapName);
        goto close_fd;
    }
    close(fd);

    fd = DmabufHeapAllocSystem3(bufferAllocator, true /* cpu_access */, len, kDmabufTestName, 0);
    if (fd < 0) {
        printf("DmabufHeapAllocSystem3() failed: %d cpu_access: true\n", fd);
        goto free_allocator;
    }

    if (!GetDmabufName(fd, name)) {
        printf("Failed to retrieve dmabuf name\n");
        goto close_fd;
    }

    if (strcmp(name, kDmabufTestName)) {
        printf("DmabufHeapAllocSystem3() did not name the dmabuf %s as expected %s\n", name,
               kDmabufTestName);
        goto close_fd;
    }
    close(fd);

    fd = DmabufHeapAllocSystem2(bufferAllocator, false /* cpu_access */, len, 0);
    if (fd < 0) {
        printf("DmabufHeapAllocSystem2() failed: %d cpu_access: false\n", fd);
        goto free_allocator;
    }
    close(fd);

    fd = DmabufHeapAlloc2(bufferAllocator, kDmabufSystemHeapName, len, 0);
    if (fd < 0) {
        printf("DmabufHeapAlloc2() failed: %d\n", fd);
        goto free_allocator;
    }

    if (!GetDmabufName(fd, name)) {
        printf("Failed to retrieve dmabuf name\n");
        goto close_fd;
    }

    if (strcmp(name, kDmabufSystemHeapName)) {
        printf("DmabufHeapAlloc2() did not name the dmabuf %s as expected %s\n", name,
               kDmabufSystemHeapName);
        goto close_fd;
    }

    if (DmabufSetName(bufferAllocator, fd, kDmabufTestName) < 0) {
        printf("DmabufSetName() failed\n");
        goto close_fd;
    }

    if (!GetDmabufName(fd, name)) {
        printf("Failed to retrieve dmabuf name\n");
        goto close_fd;
    }

    if (strcmp(name, kDmabufTestName)) {
        printf("DmabufSetName() did not name the dmabuf %s as expected %s\n", name,
               kDmabufTestName);
        goto close_fd;
    }
    close(fd);

    fd = DmabufHeapAlloc3(bufferAllocator, kDmabufSystemHeapName, len, kDmabufTestName, 0);
    if (fd < 0) {
        printf("DmabufHeapAlloc3() failed: %d\n", fd);
        goto free_allocator;
    }

    if (!GetDmabufName(fd, name)) {
        printf("Failed to retrieve dmabuf name\n");
        goto close_fd;
    }

    if (strcmp(name, kDmabufTestName)) {
        printf("DmabufHeapAlloc3() did not name the dmabuf %s as expected %s\n", name,
               kDmabufTestName);
        goto close_fd;
    }

    ptr = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (ptr == MAP_FAILED) {
        perror("mmap failed\n");
        goto close_fd;
    }

    ret = DmabufHeapCpuSyncStart2(bufferAllocator, fd, kSyncReadWrite);
    if (ret) {
        printf("DmabufHeapCpuSyncStart2() failed: %d\n", ret);
        goto unmap;
    }

    for (i = 0; i < len; i++) {
        ptr[i] = (unsigned char)i;
    }
    for (i = 0; i < len; i++) {
        if (ptr[i] != (unsigned char)i) {
            printf("%s failed wrote %zu read %d from mapped "
                   "memory\n",
                   __func__, i, ptr[i]);
            break;
        }
    }

    ret = DmabufHeapCpuSyncEnd2(bufferAllocator, fd, kSyncReadWrite);
    if (ret) {
        printf("DmabufHeapCpuSyncEnd2() failed: %d\n", ret);
    } else {
        success = true;
    }

unmap:
    munmap(ptr, len);
close_fd:
    close(fd);
free_allocator:
    FreeDmabufHeapBufferAllocator(bufferAllocator);
    if (success)
        printf("PASSED\n");
}

int main(int, char*[]) {
    libdmabufheaptest();
    return 0;
}
