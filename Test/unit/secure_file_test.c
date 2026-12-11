#include "test_framework.h"
#include "secure_file.h"
#include "testConstants.h"
#include "memory_safety.h"
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>

#if defined(__linux__)
static void test_compare_File_Unique_ID(void) {
    fileUniqueIDInfo a = {0}, b = {0};

    // The inode and deviceid must be equal for the unique IDs to be considered equal.
    a.inode = 100;
    a.deviceid = 200;

    b.inode = 100;
    b.deviceid = 200;

    TEST_ASSERT(compare_File_Unique_ID(&a, &b), "File unique IDs should be equal");

    // Test for different inodes
    b.inode = 101;
    TEST_ASSERT(!compare_File_Unique_ID(&a, &b), "File unique IDs should not be equal when inodes differ");

    // Test for different device IDs
    b.inode = 100;
    b.deviceid = 201;
    TEST_ASSERT(!compare_File_Unique_ID(&a, &b), "File unique IDs should not be equal when device IDs differ");
}

static void test_os_Get_File_Unique_Identifying_Information(void) {
    FILE *f = fopen("test.txt", "w");
    TEST_ASSERT(f != NULL, "File should open for writing unique ID test data");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    f = fopen("test.txt", "r");
    TEST_ASSERT(f != NULL, "File should open for reading unique ID test data");
    if (f == NULL) {
        return;
    }

    fileUniqueIDInfo *id1 = os_Get_File_Unique_Identifying_Information(f);
    fileUniqueIDInfo *id2 = os_Get_File_Unique_Identifying_Information(f);

    TEST_ASSERT(compare_File_Unique_ID(id1, id2), "File unique IDs should be equal");

    // Test for different files
    FILE *f2 = fopen("test2.txt", "w");
    TEST_ASSERT(f2 != NULL, "Second file should open for writing unique ID test data");
    if (f2 == NULL) {
        fclose(f);
        safe_free((void**)&id1);
        safe_free((void**)&id2);
        return;
    }
    fprintf(f2, "hello");
    fclose(f2);

    f2 = fopen("test2.txt", "r");
    TEST_ASSERT(f2 != NULL, "Second file should open for reading unique ID test data");
    if (f2 == NULL) {
        fclose(f);
        safe_free((void**)&id1);
        safe_free((void**)&id2);
        return;
    }

    fileUniqueIDInfo *id3 = os_Get_File_Unique_Identifying_Information(f2);

    TEST_ASSERT(!compare_File_Unique_ID(id1, id3), "File unique IDs should not be equal for different files");

    fclose(f);
    fclose(f2);
}

static void test_os_Is_Directory_Secure(void) {
    mkdir("secure_dir", 0700);
    char *abs_path = realpath("secure_dir", NULL);

    if (!abs_path) {
        perror("realpath failed");
        return;
    }

    TEST_ASSERT(os_Is_Directory_Secure(abs_path, NULL), "Directory should be secure");

    free(abs_path);

    char* error = NULL;
    mkdir("insecure_dir", 0777); // umask removes the permissions for group and others, so we need to explicitly set them to make it insecure.
    chmod("insecure_dir", 0777); // Make the directory writable by others, which should make it insecure.
    char *abs_bad = realpath("insecure_dir", NULL);

    if (!abs_bad) {
        perror("realpath failed");
        return;
    }

    TEST_ASSERT(!os_Is_Directory_Secure(abs_bad, &error), "Directory should not be secure");
    TEST_ASSERT(error != NULL, "Error message should be set for insecure directory");
    TEST_ASSERT(error != NULL && strstr(error, "writable by group") != NULL &&
                strstr(error, "shared system directories") != NULL,
                "Group-writable directory error should warn about shared directory permissions");
    free(error);
    error = NULL;
    TEST_ASSERT(chmod("insecure_dir", 0707) == 0, "Should set other-writable directory permissions");
    TEST_ASSERT(!os_Is_Directory_Secure(abs_bad, &error), "Directory writable by others should not be secure");
    TEST_ASSERT(error != NULL && strstr(error, "writable by others") != NULL &&
                strstr(error, "shared system directories") != NULL,
                "Other-writable directory error should warn about shared directory permissions");
    free(abs_bad);
    free(error);

    // Test for nested directories
    mkdir("secure_dir/nested_secure", 0700);
    mkdir("secure_dir/nested_secure/inner_secure", 0700);
    char *abs_nested = realpath("secure_dir/nested_secure/inner_secure", NULL);

    if (!abs_nested) {
        perror("realpath failed");
        return;
    }

    TEST_ASSERT(os_Is_Directory_Secure(abs_nested, NULL), "Nested directory should be secure");
    free(abs_nested);

    rmdir("secure_dir/nested_secure/inner_secure");
    rmdir("secure_dir/nested_secure");
    rmdir("secure_dir");
    rmdir("insecure_dir");
}

static void test_free_File_Attributes(void) {
    fileAttributes* attributes = malloc(sizeof(fileAttributes));
    TEST_ASSERT(attributes != NULL, "Memory allocation for fileAttributes successful");

    // Set some dummy values
    attributes->deviceID = 123;
    attributes->inode = 456;
    attributes->filemode = 0644;
    attributes->numberOfLinks = 1;
    attributes->userID = 1000;
    attributes->groupID = 1000;

    free_File_Attributes(&attributes);
    TEST_ASSERT(attributes == NULL, "fileAttributes pointer should be set to NULL after freeing");
}

static void test_os_Get_File_Attributes_By_Name(void) {
    FILE* f = fopen("test_attributes.txt", "w");
    TEST_ASSERT(f != NULL, "File should open for writing attribute test data");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    fileAttributes* attributes = os_Get_File_Attributes_By_Name("test_attributes.txt");
    TEST_ASSERT(attributes != NULL, "Should retrieve file attributes successfully");
    TEST_ASSERT(attributes->filesize == 5, "File size should be 5 bytes");

    free_File_Attributes(&attributes);
}

static void test_os_Get_File_Attributes_By_File(void) {
    FILE* f = fopen("test_attributes_file.txt", "w");
    TEST_ASSERT(f != NULL, "File should open for writing attribute test data");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    f = fopen("test_attributes_file.txt", "r");
    TEST_ASSERT(f != NULL, "File should open for reading attribute test data");
    if (f == NULL) {
        return;
    }
    fileAttributes* attributes = os_Get_File_Attributes_By_File(f);
    TEST_ASSERT(attributes != NULL, "Should retrieve file attributes successfully");
    TEST_ASSERT(attributes->filesize == 5, "File size should be 5 bytes");

    free_File_Attributes(&attributes);
    fclose(f);
}

static void test_free_Secure_File_Info(void) {
    secureFileInfo* fileInfo = malloc(sizeof(secureFileInfo));
    TEST_ASSERT(fileInfo != NULL, "Memory allocation for secureFileInfo successful");
    fileUniqueIDInfo* uniqueID = malloc(sizeof(fileUniqueIDInfo));
    TEST_ASSERT(uniqueID != NULL, "uniqueID allocation successful");

    uniqueID->inode = 123;
    uniqueID->deviceid = 456;

    // Set some dummy values
    fileInfo->error = SEC_FILE_SUCCESS;
    fileInfo->isValid = true;
    fileInfo->file = NULL;
    fileInfo->filename = NULL;
    fileInfo->uniqueID = uniqueID;
    fileInfo->fileno = 0;
    fileInfo->fileSize = 0;
    fileInfo->attributes = NULL;
    fileInfo->errorString = NULL;

    free_Secure_File_Info(&fileInfo);
    TEST_ASSERT(fileInfo == NULL, "secureFileInfo pointer should be set to NULL after freeing");
}

static void test_secure_Open_File(void) {
    const char* filename = "test_secure_open.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for secure open test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);
    fileExt extList[] = {{"txt"}, {"log"}, {NULL}};
    fileAttributes* realAttrs = os_Get_File_Attributes_By_Name(filename);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", extList, realAttrs, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");
    TEST_ASSERT(fileInfo->file != NULL, "secure_Open_File should have a valid FILE pointer");
    TEST_ASSERT(fileInfo->fileSize == 5, "File size should be 5 bytes");
    TEST_ASSERT(fileInfo->attributes != NULL, "File attributes should be populated");
    free_File_Attributes(&realAttrs);
    free_Secure_File_Info(&fileInfo);

    // Test for invalid mode
    const char* filename1 = "test_secure_open_invalid_mode.txt";
    FILE* f1 = fopen(filename1, "w");
    TEST_ASSERT(f1 != NULL, "File should open for invalid mode test setup");
    if (f1 == NULL) {
        return;
    }
    fprintf(f1, "hello");
    fclose(f1);
    secureFileInfo* fileInfo1 = secure_Open_File(filename1, "x", extList, NULL, NULL);
    TEST_ASSERT(fileInfo1->error == SEC_FILE_INVALID_MODE, "Should return invalid mode error for unsupported mode");
    free_Secure_File_Info(&fileInfo1);

    const char* filename2 = "test_secure_open_invalid_ext.log";
    FILE* f2 = fopen(filename2, "w");
    TEST_ASSERT(f2 != NULL, "File should open for extension test setup");
    if (f2 == NULL) {
        return;
    }
    fclose(f2);
    secureFileInfo* fileInfo2 = secure_Open_File(filename2, "r", extList, NULL, NULL);
    TEST_ASSERT(fileInfo2 != NULL, "secure_Open_File should return a valid pointer even for invalid extension");
    free_Secure_File_Info(&fileInfo2);

    // Test for invalid extension
    const char* filename3 = "test_secure_open_invalid_ext.abc";
    FILE* f3 = fopen(filename3, "w");
    TEST_ASSERT(f3 != NULL, "File should open for invalid extension test setup");
    if (f3 == NULL) {
        return;
    }
    fclose(f3);
    secureFileInfo* fileInfo3 = secure_Open_File(filename3, "r", extList, NULL, NULL);
    TEST_ASSERT(fileInfo3->error == SEC_FILE_INVALID_FILE_EXTENSION, "Should return invalid file extension error for unsupported extension");
    free_Secure_File_Info(&fileInfo3);

    // Test for case-insensitive extension match
    fileExt caseInsensitiveExtList[] = {{"TXT", true}, {NULL, false}};
    const char* filename4 = "test_secure_open_case_insensitive.TXT";
    FILE* f4 = fopen(filename4, "w");
    TEST_ASSERT(f4 != NULL, "File should open for case-insensitive extension test setup");
    if (f4 == NULL) {
        return;
    }
    fclose(f4);
    secureFileInfo* fileInfo4 = secure_Open_File(filename4, "r", caseInsensitiveExtList, NULL, NULL);
    TEST_ASSERT(fileInfo4 != NULL, "secure_Open_File should return a valid pointer for case-insensitive extension match");
    free_Secure_File_Info(&fileInfo4);

    // Test for invalid file attributes
    const char* filename5 = "test_secure_open_invalid_attrs.txt";
    FILE* f5 = fopen(filename5, "w");
    TEST_ASSERT(f5 != NULL, "File should open for invalid attributes test setup");
    if (f5 == NULL) {
        return;
    }
    fclose(f5);
    fileAttributes invalidAttrs = {0};
    invalidAttrs.deviceID = 999;
    secureFileInfo* fileInfo5 = secure_Open_File(filename5, "r", extList, &invalidAttrs, NULL);
    TEST_ASSERT(fileInfo5->error == SEC_FILE_INVALID_FILE_ATTRIBUTES, "Should return invalid file attributes error when attributes do not match");
    free_Secure_File_Info(&fileInfo5);

    const char* filename6 = "test_secure_open_invalid_unique_id.txt";
    FILE* f6 = fopen(filename6, "w");
    TEST_ASSERT(f6 != NULL, "File created successfully");
    if (f6 == NULL) {
        return;
    }
    fileUniqueIDInfo* realID = os_Get_File_Unique_Identifying_Information(f6);
    TEST_ASSERT(realID != NULL, "Real unique ID retrieved successfully");
    fileUniqueIDInfo wrongID = *realID;
    wrongID.inode += 1;
    fclose(f6);
    secureFileInfo* fileInfo6 = secure_Open_File(filename6, "r", extList, NULL, &wrongID);
    TEST_ASSERT(fileInfo6->error == SEC_FILE_INVALID_FILE_UNIQUE_ID, "Should return invalid file unique ID error when unique ID does not match");
    safe_free((void**)&realID);
    free_Secure_File_Info(&fileInfo6);

    // Test when filename is NULL
    secureFileInfo* fileInfoNULL = secure_Open_File(NULL, "r", extList, NULL, NULL);
    TEST_ASSERT(fileInfoNULL->error == SEC_FILE_FAILURE, "Should return failure when filename is NULL");
    free_Secure_File_Info(&fileInfoNULL);
}

static void test_secure_Close_File(void) {
    const char* filename = "test_secure_close.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for close test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    // Test when fileInfo = NULL
    eSecureFileError closeResult = secure_Close_File(NULL);
    TEST_ASSERT(closeResult == SEC_FILE_INVALID_SECURE_FILE, "secure_Close_File should return invalid secure file error when fileInfo is NULL");

    closeResult = secure_Close_File(fileInfo);
    TEST_ASSERT(closeResult == SEC_FILE_SUCCESS, "secure_Close_File should succeed");
    free_Secure_File_Info(&fileInfo);

    // Change fileInfo state to simulate failure closing file
    // fileInfo->error = SEC_FILE_FAILURE_CLOSING_FILE;
    // closeResult = secure_Close_File(fileInfo);
    // TEST_ASSERT(closeResult == SEC_FILE_FAILURE_CLOSING_FILE, "secure_Close_File should return failure closing file error if fileInfo is in that state");
}

static void test_secure_Read_File(void) {
    const char* filename = "test_secure_read.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for read test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    char buffer[10] = {0};
    eSecureFileError readResult = secure_Read_File(fileInfo, buffer, sizeof(buffer), 1, 5, NULL);
    TEST_ASSERT(readResult == SEC_FILE_SUCCESS, "secure_Read_File should succeed");
    TEST_ASSERT(strcmp(buffer, "hello") == 0, "Buffer should contain 'hello'");
    free_Secure_File_Info(&fileInfo);

    // Test when buffer = NULL
    secureFileInfo* fileInfo2 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    readResult = secure_Read_File(fileInfo2, NULL, sizeof(buffer), 1, 5, NULL);
    TEST_ASSERT(readResult == SEC_FILE_INVALID_PARAMETER, "Should return invalid parameter error when buffer is NULL");
    TEST_ASSERT(fileInfo2->error == SEC_FILE_INVALID_PARAMETER, "fileInfo error should be set to invalid parameter when buffer is NULL");
    free_Secure_File_Info(&fileInfo2);

    // Test when buffersize < elementsize * count
    char smallBuffer[2] = {0};
    secureFileInfo* fileInfo3 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    readResult = secure_Read_File(fileInfo3, smallBuffer, sizeof(smallBuffer), 1, 5, NULL);
    TEST_ASSERT(readResult == SEC_FILE_BUFFER_TOO_SMALL, "Should return buffer too small error when buffersize is insufficient");
    TEST_ASSERT(fileInfo3->error == SEC_FILE_BUFFER_TOO_SMALL, "fileInfo error should be set to buffer too small when buffersize is insufficient");
    free_Secure_File_Info(&fileInfo3);

    // Test when numberread is provided
    size_t numberRead = 0;
    secure_Seek_File(fileInfo, 0, SEEK_SET);
    secureFileInfo* fileInfo4 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    readResult = secure_Read_File(fileInfo4, buffer, sizeof(buffer), 1, 5, &numberRead);
    TEST_ASSERT(readResult == SEC_FILE_SUCCESS, "secure_Read_File should succeed when numberread is provided");
    TEST_ASSERT(numberRead == 5, "numberread should be set to the number of elements read");
    free_Secure_File_Info(&fileInfo4);

    // Test when count is 0
    secureFileInfo* fileInfo5 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    readResult = secure_Read_File(fileInfo5, buffer, sizeof(buffer), 1, 0, NULL);
    TEST_ASSERT(readResult == SEC_FILE_SUCCESS, "secure_Read_File should succeed when count is 0");
    free_Secure_File_Info(&fileInfo5);

    // Test when elementsize is 0
    secureFileInfo* fileInfo6 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    readResult = secure_Read_File(fileInfo6, buffer, sizeof(buffer), 0, 5, NULL);
    TEST_ASSERT(readResult == SEC_FILE_SUCCESS, "secure_Read_File should succeed when elementsize is 0");
    free_Secure_File_Info(&fileInfo6);

    // Test when readResult is less than count (partial read)
    numberRead = 0;
    secure_Seek_File(fileInfo, 0, SEEK_SET);
    secureFileInfo* fileInfo7 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    readResult = secure_Read_File(fileInfo7, buffer, sizeof(buffer), 1, 6, &numberRead);
    TEST_ASSERT(readResult == SEC_FILE_END_OF_FILE_REACHED, "secure_Read_File should return end of file error when reading past the end of the file");
    free_Secure_File_Info(&fileInfo7);

    secureFileInfo* fileInfo8 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    fileInfo8->error = SEC_FILE_FAILURE_CLOSING_FILE;
    readResult = secure_Read_File(fileInfo8, buffer, sizeof(buffer), 1, 5, NULL);
    TEST_ASSERT(readResult == SEC_FILE_FAILURE_CLOSING_FILE, "secure_Read_File should return failure closing file error if fileInfo is in that state");
    free_Secure_File_Info(&fileInfo8);

    // Test for an empty file
    const char* emptyFilename = "test_secure_read_empty.txt";
    f = fopen(emptyFilename, "w");
    TEST_ASSERT(f != NULL, "Empty file should open for read test setup");
    if (f == NULL) {
        return;
    }
    fclose(f);
    secureFileInfo* emptyFileInfo = secure_Open_File(emptyFilename, "r", NULL, NULL, NULL);
    readResult = secure_Read_File(emptyFileInfo, buffer, sizeof(buffer), 1, 5, &numberRead);
    TEST_ASSERT(readResult == SEC_FILE_READ_WRITE_ERROR, "secure_Read_File should return read/write error when reading from an empty file");
    free_Secure_File_Info(&emptyFileInfo);

    // Test when reading from a write-only file
    secureFileInfo* writeOnlyInfo = secure_Open_File(filename, "w", NULL, NULL, NULL);
    readResult = secure_Read_File(writeOnlyInfo, buffer, sizeof(buffer), 1, 5, NULL);
    TEST_ASSERT(readResult == SEC_FILE_READ_WRITE_ERROR, "secure_Read_File should return read/write error when reading from a write-only file");
    free_Secure_File_Info(&writeOnlyInfo);

    // Test when fileInfo = NULL
    readResult = secure_Read_File(NULL, buffer, sizeof(buffer), 1, 5, NULL);
    TEST_ASSERT(readResult == SEC_FILE_INVALID_SECURE_FILE, "secure_Read_File should return invalid secure file error when fileInfo is NULL");
}

static void test_secure_Write_File(void) {
    const char* filename = "test_secure_write.txt";
    secureFileInfo* fileInfo = secure_Open_File(filename, "w", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    const char* data = "hello";
    // Test when fileInfo = NULL
    eSecureFileError writeResult = secure_Write_File(NULL, (void*)data, strlen(data), 1, strlen(data), NULL);
    TEST_ASSERT(writeResult == SEC_FILE_INVALID_SECURE_FILE, "secure_Write_File should return invalid secure file error when fileInfo is NULL");

    // Test when buffer = NULL
    writeResult = secure_Write_File(fileInfo, NULL, strlen(data), 1, strlen(data), NULL);
    TEST_ASSERT(writeResult == SEC_FILE_INVALID_PARAMETER, "secure_Write_File should return invalid parameter error when buffer is NULL");
    free_Secure_File_Info(&fileInfo);

    // Test when buffersize < elementsize * count
    secureFileInfo* fileInfo2 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    writeResult = secure_Write_File(fileInfo2, (void*)data, 2, 1, strlen(data), NULL);
    TEST_ASSERT(writeResult == SEC_FILE_BUFFER_TOO_SMALL, "secure_Write_File should return buffer too small error when buffersize is insufficient");
    free_Secure_File_Info(&fileInfo2);

    // Test when numberwritten is provided
    size_t numberWritten = 0;
    secureFileInfo* fileInfo3 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    writeResult = secure_Write_File(fileInfo3, (void*)data, strlen(data), 1, strlen(data), &numberWritten);
    TEST_ASSERT(writeResult == SEC_FILE_SUCCESS, "secure_Write_File should succeed when numberwritten is provided");
    TEST_ASSERT(numberWritten == strlen(data), "numberwritten should be set to the number of elements written");
    free_Secure_File_Info(&fileInfo3);

    // Test when count is 0
    secureFileInfo* fileInfo4 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    writeResult = secure_Write_File(fileInfo4, (void*)data, strlen(data), 1, 0, NULL);
    TEST_ASSERT(writeResult == SEC_FILE_SUCCESS, "secure_Write_File should succeed when count is 0");
    free_Secure_File_Info(&fileInfo4);

    // Test when elementsize is 0
    secureFileInfo* fileInfo5 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    writeResult = secure_Write_File(fileInfo5, (void*)data, strlen(data), 0, strlen(data), NULL);
    TEST_ASSERT(writeResult == SEC_FILE_SUCCESS, "secure_Write_File should succeed when elementsize is 0");
    free_Secure_File_Info(&fileInfo5);

    secureFileInfo* fileInfo6 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    fileInfo6->error = SEC_FILE_FAILURE_CLOSING_FILE;
    writeResult = secure_Write_File(fileInfo6, (void*)data, strlen(data), 1, strlen(data), NULL);
    TEST_ASSERT(writeResult == SEC_FILE_FAILURE_CLOSING_FILE, "secure_Write_File should return failure closing file error if fileInfo is in that state");
    free_Secure_File_Info(&fileInfo6);

    // Test for writing to a read-only file
    secureFileInfo* readOnlyInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    writeResult = secure_Write_File(readOnlyInfo, (void*)data, strlen(data), 1, strlen(data), NULL);
    TEST_ASSERT(writeResult == SEC_FILE_READ_WRITE_ERROR, "secure_Write_File should return read/write error when writing to a read-only file");
    free_Secure_File_Info(&readOnlyInfo);

    // Test for writing to a file and then reading it back to verify the contents
    const char* filename2 = "test_secure_write2.txt";
    secureFileInfo* writeFileInfo = secure_Open_File(filename2, "w", NULL, NULL, NULL);
    writeResult = secure_Write_File(writeFileInfo, (void*)data, strlen(data), 1, strlen(data), NULL);
    TEST_ASSERT(writeResult == SEC_FILE_SUCCESS, "secure_Write_File should succeed");
    secure_Close_File(writeFileInfo);
    free_Secure_File_Info(&writeFileInfo);

    // Verify the file was written correctly
    FILE* f = fopen(filename2, "r");
    TEST_ASSERT(f != NULL, "File should be opened successfully for verification");
    if (f != NULL)
    {
        char buffer[10] = {0};
        fread(buffer, 1, sizeof(buffer), f);
        fclose(f);
        TEST_ASSERT(strcmp(buffer, "hello") == 0, "File should contain 'hello'");
    }
}

static void test_secure_Seek_File(void) {
    const char* filename = "test_secure_seek.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for seek test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello world");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    // Test when fileInfo = NULL
    eSecureFileError result = secure_Seek_File(NULL, 0, SEEK_SET);
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_Seek_File should return invalid secure file error when fileInfo is NULL");

    // Test when initialPosition is invalid
    result = secure_Seek_File(fileInfo, 6, -1);
    TEST_ASSERT(result == SEC_FILE_SEEK_FAILURE, "secure_Seek_File should return seek failure error when initialPosition is invalid");

    // Move the file position to 6 (after "hello ")
    long pos = 6;
    result = secure_Seek_File(fileInfo, pos, SEEK_SET);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Seek_File should succeed");

    // Read the next 5 characters ("world")
    char buffer[10] = {0};
    eSecureFileError readResult = secure_Read_File(fileInfo, buffer, sizeof(buffer), 1, 5, NULL);
    TEST_ASSERT(readResult == SEC_FILE_SUCCESS, "secure_Read_File should succeed");
    TEST_ASSERT(strcmp(buffer, "world") == 0, "Buffer should contain 'world'");
    free_Secure_File_Info(&fileInfo);

    secureFileInfo* fileInfo2 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    fileInfo2->error = SEC_FILE_FAILURE_CLOSING_FILE;
    result = secure_Seek_File(fileInfo2, 0, SEEK_SET);
    TEST_ASSERT(result == SEC_FILE_FAILURE_CLOSING_FILE, "secure_Seek_File should return failure closing file error if fileInfo is in that state");
    free_Secure_File_Info(&fileInfo2);
}

static void test_secure_Rewind_File(void) {
    const char* filename = "test_secure_rewind.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for rewind test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello world");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    // Move the file position to 6 (after "hello ")
    long pos = 6;
    eSecureFileError result = secure_Seek_File(fileInfo, pos, SEEK_SET);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Seek_File should succeed");

    // Test when fileInfo = NULL
    result = secure_Rewind_File(NULL);
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_Rewind_File should return invalid secure file error when fileInfo is NULL");

    // Rewind the file back to the beginning
    eSecureFileError rewindResult = secure_Rewind_File(fileInfo);
    TEST_ASSERT(rewindResult == SEC_FILE_SUCCESS, "secure_Rewind_File should succeed");

    // Read the first 5 characters ("hello")
    char buffer[10] = {0};
    eSecureFileError readResult = secure_Read_File(fileInfo, buffer, sizeof(buffer), 1, 5, NULL);
    TEST_ASSERT(readResult == SEC_FILE_SUCCESS, "secure_Read_File should succeed");
    TEST_ASSERT(strcmp(buffer, "hello") == 0, "Buffer should contain 'hello'");
    free_Secure_File_Info(&fileInfo);

    // Test when file is in failure closing state
    secureFileInfo* fileInfo2 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    fileInfo2->error = SEC_FILE_FAILURE_CLOSING_FILE;
    result = secure_Rewind_File(fileInfo2);
    TEST_ASSERT(result == SEC_FILE_FAILURE_CLOSING_FILE, "secure_Rewind_File should return failure closing file error if file is in that state");
    free_Secure_File_Info(&fileInfo2);
}

static void test_secure_Tell_File(void) {
    const char* filename = "test_secure_tell.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for tell test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello world");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    // Test when fileInfo = NULL
    oscoffset_t tellResult = secure_Tell_File(NULL);
    TEST_ASSERT(tellResult == -1, "secure_Tell_File should return -1 when fileInfo is NULL");

    // Move the file position to 6 (after "hello ")
    long pos = 6;
    eSecureFileError result = secure_Seek_File(fileInfo, pos, SEEK_SET);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Seek_File should succeed");
    oscoffset_t currentPos = secure_Tell_File(fileInfo);
    TEST_ASSERT(currentPos == pos, "secure_Tell_File should return the correct file position");
    free_Secure_File_Info(&fileInfo);

    secureFileInfo* fileInfo2 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    fileInfo2->error = SEC_FILE_FAILURE_CLOSING_FILE;
    tellResult = secure_Tell_File(fileInfo2);
    TEST_ASSERT(tellResult == -1, "secure_Tell_File should return -1 when fileInfo is in failure closing state");
    free_Secure_File_Info(&fileInfo2);

    // Test when FILE pointer is NULL
    secureFileInfo* fileInfo3 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo3 != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo3->isValid, "secure_Open_File should return valid file info");
    fileInfo3->file = NULL;
    tellResult = secure_Tell_File(fileInfo3);
    TEST_ASSERT(tellResult == -1, "secure_Tell_File should return -1 when FILE pointer is NULL");
    free_Secure_File_Info(&fileInfo3);
}

static void test_secure_Remove_File(void) {
    const char* filename = "test_secure_remove.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for remove test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello world");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r+", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    eSecureFileError result = secure_Remove_File(fileInfo);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Remove_File should succeed");
    TEST_ASSERT(!os_File_Exists(filename), "File should be removed");

    secure_Close_File(fileInfo);
    free_Secure_File_Info(&fileInfo);
}

static void test_secure_Delete_File_By_Name(void) {
    const char* filename = "test_secure_delete_by_name1.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for delete test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello world");
    fclose(f);

    // Test when filename = NULL
    eSecureFileError result = secure_Delete_File_By_Name(NULL, SEC_DELETE_NAME_FAIL_IF_OPEN);
    TEST_ASSERT(result == SEC_FILE_INVALID_PATH, "secure_Delete_File_By_Name should return invalid parameter error when filename is NULL");

    // If file is open, SEC_DELETE_NAME_UNLINK_IF_OPEN should succeed by unlinking the file
    f = fopen(filename, "r");
    TEST_ASSERT(f != NULL, "File should open for unlink-while-open test");
    if (f == NULL) {
        return;
    }
    result = secure_Delete_File_By_Name(filename, SEC_DELETE_NAME_UNLINK_IF_OPEN);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Delete_File_By_Name should succeed with unlink if file is open");
    TEST_ASSERT(!os_File_Exists(filename), "File should be unlinked and not exist");
    fclose(f);

    // Create the file again for the next test
    f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should reopen for delete test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello world");
    fclose(f);

    // Test when path is invalid
    const char* badPath = "invalid_path_###";
    result = secure_Delete_File_By_Name(badPath, SEC_DELETE_NAME_FAIL_IF_OPEN);
    TEST_ASSERT(result == SEC_FILE_INVALID_PATH, "Should fail when full path resolution fails");

    result = secure_Delete_File_By_Name(filename, SEC_DELETE_NAME_FAIL_IF_OPEN);
    printf("Result of deleting non-existent file: %d\n", result);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Delete_File_By_Name should succeed");
    TEST_ASSERT(!os_File_Exists(filename), "File should be removed");

    // Test for a not secure directory
    system("mkdir insecure_dir");
    system("chmod 777 insecure_dir");

    const char* filename2 = "insecure_dir/test.txt";
    FILE* f2 = fopen(filename2, "w");
    TEST_ASSERT(f2 != NULL, "File should open in insecure directory for delete test setup");
    if (f2 == NULL) {
        rmdir("insecure_dir");
        return;
    }
    fprintf(f2, "Hello world");
    fclose(f2);

    result = secure_Delete_File_By_Name(filename2, SEC_DELETE_NAME_FAIL_IF_OPEN);
    TEST_ASSERT(result == SEC_FILE_INSECURE_PATH, "Should fail when parent directory is not secure");

    remove(filename2);
    rmdir("insecure_dir");

    // Test when the directory does not have write permissions
    system("mkdir secure_dir");

    const char* filename3 = "secure_dir/test_secure_delete_by_name3.txt";
    FILE* f3 = fopen(filename3, "w");
    TEST_ASSERT(f3 != NULL, "File should open for directory permission test setup");
    if (f3 == NULL) {
        rmdir("secure_dir");
        return;
    }
    fprintf(f3, "hello world");
    fclose(f3);

    system("chmod 555 secure_dir");

    result = secure_Delete_File_By_Name(filename3, SEC_DELETE_NAME_FAIL_IF_OPEN);
    TEST_ASSERT(result == SEC_FILE_FAILURE, "Should return failure when remove fails");

    // Test when read permissions are removed from the file
    system("chmod 000 secure_dir/test_secure_delete_by_name3.txt");
    result = secure_Delete_File_By_Name(filename3, SEC_DELETE_NAME_UNLINK_IF_OPEN);
    TEST_ASSERT(result == SEC_FILE_FAILURE, "Should return failure when unlink also fails due to permissions");

    system("chmod 755 secure_dir");

    result = secure_Delete_File_By_Name(filename3, SEC_DELETE_NAME_FAIL_IF_OPEN);
    TEST_ASSERT(result == SEC_FILE_CANNOT_REMOVE_FILE_STILL_OPEN, "Should return cannot remove file still open when remove fails due to permissions");

    result = secure_Delete_File_By_Name(filename3, SEC_DELETE_NAME_UNLINK_IF_OPEN);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "Should succeed with unlink if remove fails due to permissions");

    remove(filename3);
    rmdir("secure_dir");
}

static void test_secure_Flush_File(void) {
    const char* filename = "test_secure_flush.txt";
    secureFileInfo* fileInfo = secure_Open_File(filename, "w", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    const char* data = "hello";
    eSecureFileError writeResult = secure_Write_File(fileInfo, (void*)data, strlen(data), 1, strlen(data), NULL);
    TEST_ASSERT(writeResult == SEC_FILE_SUCCESS, "secure_Write_File should succeed");

    // Test when fileInfo = NULL
    eSecureFileError flushResult = secure_Flush_File(NULL);
    TEST_ASSERT(flushResult == SEC_FILE_INVALID_SECURE_FILE, "secure_Flush_File should return invalid secure file error when fileInfo is NULL");

    flushResult = secure_Flush_File(fileInfo);
    TEST_ASSERT(flushResult == SEC_FILE_SUCCESS, "secure_Flush_File should succeed");

    // Verify the file was written correctly
    FILE* f = fopen(filename, "r");
    TEST_ASSERT(f != NULL, "File should open for flush verification");
    if (f != NULL) {
        char buffer[10] = {0};
        fread(buffer, 1, sizeof(buffer), f);
        fclose(f);
        TEST_ASSERT(strcmp(buffer, "hello") == 0, "File should contain 'hello'");
    }

    secure_Close_File(fileInfo);
    free_Secure_File_Info(&fileInfo);

    secureFileInfo* fileInfo2 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    fileInfo2->error = SEC_FILE_FAILURE_CLOSING_FILE;
    flushResult = secure_Flush_File(fileInfo2);
    TEST_ASSERT(flushResult == SEC_FILE_FAILURE_CLOSING_FILE, "secure_Flush_File should return failure closing file error if fileInfo is in that state");
    free_Secure_File_Info(&fileInfo2);
}

static void test_secure_GetPos_File(void) {
    const char* filename = "test_secure_getpos.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for get-position test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello world");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo != NULL && fileInfo->isValid && fileInfo->file != NULL, "secure_Open_File should return an open file");
    if (fileInfo == NULL || !fileInfo->isValid || fileInfo->file == NULL) {
        free_Secure_File_Info(&fileInfo);
        return;
    }

    fpos_t pos;
    eSecureFileError result = secure_GetPos_File(fileInfo, &pos);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_GetPos_File should succeed");
    long current = ftell(fileInfo->file);
    TEST_ASSERT(current == 0, "Initial file position should be 0");

    // Move the file position to 6 (after "hello ")
    long offset = 6;
    result = secure_Seek_File(fileInfo, offset, SEEK_SET);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Seek_File should succeed");

    result = secure_GetPos_File(fileInfo, &pos);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_GetPos_File should succeed");
    current = ftell(fileInfo->file);
    TEST_ASSERT(current == offset, "File position should be updated to the offset");

    // Test when pos == NULL
    result = secure_GetPos_File(fileInfo, NULL);
    TEST_ASSERT(result == SEC_FILE_INVALID_PARAMETER, "secure_GetPos_File should return invalid parameter error when pos is NULL");
    TEST_ASSERT(fileInfo->error == SEC_FILE_INVALID_PARAMETER, "fileInfo error should be set to invalid parameter when pos is NULL");

    // Test when fileInfo = NULL
    result = secure_GetPos_File(NULL, &pos);
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_GetPos_File should return invalid secure file error when fileInfo is NULL");
    free_Secure_File_Info(&fileInfo);

    secureFileInfo* fileInfo2 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    fileInfo2->error = SEC_FILE_FAILURE_CLOSING_FILE;
    result = secure_GetPos_File(fileInfo2, &pos);
    TEST_ASSERT(result == SEC_FILE_FAILURE_CLOSING_FILE, "secure_GetPos_File should return failure closing file error if fileInfo is in that state");
    free_Secure_File_Info(&fileInfo2);

    secureFileInfo* fileInfo3 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo3 != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo3->isValid, "secure_Open_File should return valid file info");

    // Test when file is closed
    TEST_ASSERT(fileInfo3->file != NULL, "File should be open before testing closed-file state");
    if (fileInfo3->file == NULL) {
        free_Secure_File_Info(&fileInfo3);
        return;
    }
    secure_Close_File(fileInfo3);
    result = secure_GetPos_File(fileInfo3, &pos);
    TEST_ASSERT(result == SEC_FILE_INVALID_FILE, "secure_GetPos_File should return invalid file when file is closed");
    free_Secure_File_Info(&fileInfo3);
}

static void test_secure_SetPos_File(void) {
    const char* filename = "test_secure_setpos.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for set-position test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello world");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo != NULL && fileInfo->isValid && fileInfo->file != NULL, "secure_Open_File should return an open file");
    if (fileInfo == NULL || !fileInfo->isValid || fileInfo->file == NULL) {
        free_Secure_File_Info(&fileInfo);
        return;
    }

    // Move to position 6
    long offset = 6;
    eSecureFileError result = secure_Seek_File(fileInfo, offset, SEEK_SET);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Seek_File should succeed");

    fpos_t pos;
    result = secure_GetPos_File(fileInfo, &pos);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_GetPos_File should succeed");

    result = secure_Seek_File(fileInfo, 0, SEEK_SET);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Seek_File should succeed");

    long current = ftell(fileInfo->file);
    TEST_ASSERT(current == 0, "Position should now be 0");

    // Restore position using fpos_t
    result = secure_SetPos_File(fileInfo, &pos);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_SetPos_File should succeed");
    current = ftell(fileInfo->file);
    TEST_ASSERT(current == offset, "File position should be restored to 6");
    free_Secure_File_Info(&fileInfo);

    // Test when pos == NULL
    secureFileInfo* fileInfo2 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    result = secure_SetPos_File(fileInfo2, NULL);
    TEST_ASSERT(result == SEC_FILE_INVALID_PARAMETER, "secure_SetPos_File should return invalid parameter error when pos is NULL");
    TEST_ASSERT(fileInfo2->error == SEC_FILE_INVALID_PARAMETER, "fileInfo error should be set to invalid parameter when pos is NULL");
    free_Secure_File_Info(&fileInfo2);

    // Test when fileInfo = NULL
    result = secure_SetPos_File(NULL, &pos);
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_SetPos_File should return invalid secure file error when fileInfo is NULL");

    secureFileInfo* fileInfo3 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    fileInfo3->error = SEC_FILE_FAILURE_CLOSING_FILE;
    result = secure_SetPos_File(fileInfo3, &pos);
    TEST_ASSERT(result == SEC_FILE_FAILURE_CLOSING_FILE, "secure_SetPos_File should return failure closing file error if fileInfo is in that state");
    free_Secure_File_Info(&fileInfo3);

    secureFileInfo* fileInfo4 = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo4 != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo4->isValid, "secure_Open_File should return valid file info");
    free_Secure_File_Info(&fileInfo4);
}

static eSecureFileError test_wrapper_vfprintf(secureFileInfo* fileInfo, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    eSecureFileError result = secure_vfprintf_File(fileInfo, fmt, args);

    va_end(args);
    return result;
}

static void test_secure_vfprintf_File(void) {
    const char* filename = "test_secure_vfprintf.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for vfprintf test setup");
    if (f == NULL) {
        return;
    }
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "w", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    eSecureFileError result = test_wrapper_vfprintf(fileInfo, "Hello %s!", "world");
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_vfprintf_File should succeed");
    secure_Close_File(fileInfo);
    free_Secure_File_Info(&fileInfo);

    // Verify the file was written correctly
    f = fopen(filename, "r");
    TEST_ASSERT(f != NULL, "File should open for vfprintf verification");
    if (f != NULL) {
        char buffer[20] = {0};
        fread(buffer, 1, sizeof(buffer), f);
        fclose(f);
        TEST_ASSERT(strcmp(buffer, "Hello world!") == 0, "File should contain 'Hello world!'");
    }

   // Test for incomplete format
   secureFileInfo* fileInfo2 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    result = test_wrapper_vfprintf(fileInfo2, "Hello %");
    TEST_ASSERT(result == SEC_FILE_READ_WRITE_ERROR, "secure_vfprintf_File should return read/write error for invalid format string");
    printf("Result of invalid format string: %d\n", result);
    free_Secure_File_Info(&fileInfo2);

    // Test when fileInfo = NULL
    result = test_wrapper_vfprintf(NULL, "This should fail");
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_vfprintf_File should return invalid secure file error when fileInfo is NULL");

    // Test when format = NULL
    secureFileInfo* fileInfo3 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    result = test_wrapper_vfprintf(fileInfo3, NULL);
    TEST_ASSERT(result == SEC_FILE_INVALID_PARAMETER, "secure_vfprintf_File should return invalid parameter error when format is NULL");
    TEST_ASSERT(fileInfo3->error == SEC_FILE_INVALID_PARAMETER, "fileInfo error should be set to invalid parameter when format is NULL");
    free_Secure_File_Info(&fileInfo3);

    secureFileInfo* fileInfo4 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    fileInfo4->error = SEC_FILE_FAILURE_CLOSING_FILE;
    result = test_wrapper_vfprintf(fileInfo4, "This should fail");
    TEST_ASSERT(result == SEC_FILE_FAILURE_CLOSING_FILE, "secure_vfprintf_File should return failure closing file error if fileInfo is in that state");
    free_Secure_File_Info(&fileInfo4);
}

static void test_secure_fprintf_File(void) {
    const char* filename = "test_secure_fprintf.txt";
    secureFileInfo* fileInfo = secure_Open_File(filename, "w", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    eSecureFileError result = secure_fprintf_File(fileInfo, "Hello %s!", "world");
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fprintf_File should succeed");
    secure_Close_File(fileInfo);
    free_Secure_File_Info(&fileInfo);

    // Verify the file was written correctly
    FILE* f = fopen(filename, "r");
    TEST_ASSERT(f != NULL, "File should open for fprintf verification");
    if (f != NULL) {
        char buffer[20] = {0};
        fread(buffer, 1, sizeof(buffer), f);
        fclose(f);
        TEST_ASSERT(strcmp(buffer, "Hello world!") == 0, "File should contain 'Hello world!'");
    }

    // Test when format = NULL
    secureFileInfo* fileInfo2 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    result = secure_fprintf_File(fileInfo2, NULL);
    TEST_ASSERT(result == SEC_FILE_INVALID_PARAMETER, "secure_fprintf_File should return invalid parameter error when format is NULL");
    TEST_ASSERT(fileInfo2->error == SEC_FILE_INVALID_PARAMETER, "fileInfo error should be set to invalid parameter when format is NULL");
    free_Secure_File_Info(&fileInfo2);

    // Test when fileInfo = NULL
    result = secure_fprintf_File(NULL, "This should fail");
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_fprintf_File should return invalid secure file error when fileInfo is NULL");

    secureFileInfo* fileInfo3 = secure_Open_File(filename, "w", NULL, NULL, NULL);
    fileInfo3->error = SEC_FILE_FAILURE_CLOSING_FILE;
    result = secure_fprintf_File(fileInfo3, "This should fail");
    TEST_ASSERT(result == SEC_FILE_FAILURE_CLOSING_FILE, "secure_fprintf_File should return failure closing file error if fileInfo is in that state");
    free_Secure_File_Info(&fileInfo3);
}

static void test_os_Directory_Exists(void) {
    mkdir("test_dir_exists", 0700);
    char* abs_path = realpath("test_dir_exists", NULL);
    TEST_ASSERT(os_Directory_Exists(abs_path), "Directory should exist");
    rmdir("test_dir_exists");
    TEST_ASSERT(!os_Directory_Exists(abs_path), "Directory should not exist");
    free(abs_path);
}

static void test_os_File_Exists(void) {
    const char* filename = "test_file_exists.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for file-exists test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    TEST_ASSERT(os_File_Exists(filename), "File should exist");

    remove(filename);
    TEST_ASSERT(!os_File_Exists(filename), "File should not exist");
}

static void test_os_Create_Directory(void) {
    const char* dirname = "test_create_directory";
    eSecureFileError result = os_Create_Directory(dirname);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "os_Create_Directory should succeed");
    TEST_ASSERT(os_Directory_Exists(dirname), "Directory should exist after creation");

    rmdir(dirname);
}

static void test_os_Create_Secure_Directory(void) {
    const char* dirname = "test_create_secure_directory";
    eSecureFileError result = os_Create_Secure_Directory(dirname);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "os_Create_Secure_Directory should succeed");
    TEST_ASSERT(os_Directory_Exists(dirname), "Directory should exist after creation");

    // Verify the directory is secure
    char* abs_path = realpath(dirname, NULL);
    TEST_ASSERT(os_Is_Directory_Secure(abs_path, NULL), "Directory should be secure");
    free(abs_path);

    rmdir(dirname);
}

static void test_get_Full_Path(void) {
    const char* filename = "test_full_path.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for full-path test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    char fullpath[260] = {0};
    char* abs_path = realpath(filename, NULL);
    TEST_ASSERT(abs_path != NULL, "realpath should succeed");
    eReturnValues result = get_Full_Path(abs_path, fullpath);
    TEST_ASSERT(result == SUCCESS, "get_Full_Path should succeed");
    TEST_ASSERT(strlen(fullpath) > 0, "Full path should not be empty");
    free(abs_path);

    remove(filename);
}

static void test_replace_File_Name_In_Path(void) {
    char filename[] = "test_replace_filename.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for filename replacement test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    // When fullpath is invalid, replace_File_Name_In_Path should fail
    eReturnValues result = replace_File_Name_In_Path(filename, "newfile.txt");
    TEST_ASSERT(result == FAILURE, "replace_File_Name_In_Path should fail with invalid fullpath");

    char fullpath[260] = {0};
    char* abs_path = realpath(filename, NULL);
    TEST_ASSERT(abs_path != NULL, "realpath should succeed");
    result = get_Full_Path(abs_path, fullpath);
    TEST_ASSERT(result == SUCCESS, "get_Full_Path should succeed");

    result = replace_File_Name_In_Path(fullpath, "newfile.txt");
    TEST_ASSERT(result == SUCCESS, "replace_File_Name_In_Path should succeed");
    TEST_ASSERT(strstr(fullpath, "newfile.txt") != NULL, "The path should contain the new filename");

    free(abs_path);
    remove(filename);
}

static void test_os_Get_File_Size(void) {
    FILE* f = fopen("test_file_size.txt", "w");
    TEST_ASSERT(f != NULL, "File should open for file-size test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello world");
    fclose(f);

    // Reopen the file to get a valid file pointer
    f = fopen("test_file_size.txt", "r");
    TEST_ASSERT(f != NULL, "File should reopen for file-size verification");
    if (f == NULL) {
        return;
    }
    size_t fileSize = os_Get_File_Size(f);
    TEST_ASSERT(fileSize == 11, "File size should be 11 bytes");
    fclose(f);
    remove("test_file_size.txt");
}

#if defined(_WIN32)
static void test_exact_Compare_SIDS_And_DACL_Strings(void) {
    const char* sidAndDACL1 = "S-1-5-21-3623811015-3361044348-30300820-1013:D:(A;;FA;;;S-1-1-0)";
    const char* sidAndDACL2 = "S-1-5-21-3623811015-3361044348-30300820-1013:D:(A;;FA;;;S-1-1-0)";
    const char* sidAndDACL3 = "S-1-5-21-3623811015-3361044348-30300820-1014:D:(A;;FA;;;S-1-1-0)";

    TEST_ASSERT(exact_Compare_SIDS_And_DACL_Strings(sidAndDACL1, sidAndDACL2), "SID and DACL strings should be considered equal");
    TEST_ASSERT(!exact_Compare_SIDS_And_DACL_Strings(sidAndDACL1, sidAndDACL3), "SID and DACL strings should not be considered equal");
}
#endif

static void test_generate_Log_Name(void) {
    FILE* f = fopen("test_log_name.txt", "w");
    TEST_ASSERT(f != NULL, "File should open for log-name test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    char* logName = generate_Log_Name(NAMING_SERIAL_NUMBER_DATE_TIME, "device123", strlen("device123"), NULL, 0, "logfile", strlen("logfile"), "txt", strlen("txt"));
    TEST_ASSERT(logName != NULL, "generate_Log_Name should return a valid pointer");
    TEST_ASSERT(strstr(logName, "device123") != NULL, "Log name should contain the device identifier");
    TEST_ASSERT(strstr(logName, "logfile") != NULL, "Log name should contain the log name");
    TEST_ASSERT(strstr(logName, "txt") != NULL, "Log name should contain the log extension");
    free(logName);

    // Naming convention with serial number only
    logName = generate_Log_Name(NAMING_SERIAL_NUMBER_ONLY, "device123", strlen("device123"), NULL, 0, "logfile", strlen("logfile"), ".txt", strlen(".txt"));
    TEST_ASSERT(logName != NULL, "generate_Log_Name should return a valid pointer");
    TEST_ASSERT(strstr(logName, "device123") != NULL, "Log name should contain the device identifier");
    free(logName);

    // Naming convention = NAMING_BYUSER
    logName = generate_Log_Name(NAMING_BYUSER, "device123", strlen("device123"), NULL, 0, "logfile", strlen("logfile"), "txt", strlen("txt"));
    TEST_ASSERT(logName != NULL, "generate_Log_Name should return a valid pointer");
    free(logName);

    // Test when logName is NULL
    logName = generate_Log_Name(NAMING_SERIAL_NUMBER_DATE_TIME, "device123", strlen("device123"), NULL, 0, NULL, 0, "txt", strlen("txt"));
    TEST_ASSERT(logName != NULL, "generate_Log_Name should return a valid pointer when log name is NULL");
    TEST_ASSERT(strstr(logName, "unknown") != NULL, "Log name should contain 'unknown' when log name is NULL");
    free(logName);

    // Test when logPath != NULL and > 0
    logName = generate_Log_Name(NAMING_SERIAL_NUMBER_DATE_TIME, "device123", strlen("device123"), "/logs", strlen("/logs"), "logfile", strlen("logfile"), "txt", strlen("txt"));
    TEST_ASSERT(logName != NULL, "generate_Log_Name should return a valid pointer when logPath is provided");
    TEST_ASSERT(strstr(logName, "/logs") != NULL, "Log name should contain the log path");
    free(logName);

    // Test when logExt is NULL
    logName = generate_Log_Name(NAMING_SERIAL_NUMBER_DATE_TIME, "device123", strlen("device123"), NULL, 0, "logfile", strlen("logfile"), NULL, 0);
    TEST_ASSERT(logName != NULL, "generate_Log_Name should return a valid pointer when log extension is NULL");
    free(logName);

    // Test when device identifier is NULL
    logName = generate_Log_Name(NAMING_SERIAL_NUMBER_DATE_TIME, NULL, 0, NULL, 0, "logfile", strlen("logfile"), "txt", strlen("txt"));
    TEST_ASSERT(logName == NULL, "generate_Log_Name should return NULL when device identifier is NULL");
}

static void test_create_And_Open_Secure_Log_File(void) {
    secureFileInfo* fileInfo = NULL;

    // Test when deviceIdentifier is NULL
    eReturnValues result = create_And_Open_Secure_Log_File(NULL, 0, &fileInfo, NAMING_SERIAL_NUMBER_DATE_TIME, NULL, 0, "logfile", strlen("logfile"), "txt", strlen("txt"));
    TEST_ASSERT(result == BAD_PARAMETER, "Function should return BAD_PARAMETER when device identifier is NULL");
    free_Secure_File_Info(&fileInfo);

    // Test for insecure path
    secureFileInfo* fileInfo2 = NULL;
    system("mkdir insecure_dir");
    system("chmod 777 insecure_dir");
    result = create_And_Open_Secure_Log_File("device123", strlen("device123"), &fileInfo2, NAMING_SERIAL_NUMBER_DATE_TIME, "insecure_dir", strlen("insecure_dir"), "logfile", strlen("logfile"), "txt", strlen("txt"));
    TEST_ASSERT(result == INSECURE_PATH, "Function should return INSECURE_PATH when log path is not secure");
    rmdir("insecure_dir");
    free_Secure_File_Info(&fileInfo2);

    secureFileInfo* fileInfo3 = NULL;
    result = create_And_Open_Secure_Log_File("device123", strlen("device123"), &fileInfo3, NAMING_SERIAL_NUMBER_DATE_TIME, NULL, 0, "logfile", strlen("logfile"), "txt", strlen("txt"));
    TEST_ASSERT(result == SUCCESS, "Function should succeed");
    TEST_ASSERT(fileInfo3 != NULL, "fileInfo should be allocated");
    if (fileInfo3 != NULL) {
        TEST_ASSERT(fileInfo3->isValid, "File info should be valid");
        TEST_ASSERT(fileInfo3->file != NULL, "File pointer should be valid");
        TEST_ASSERT(fileInfo3->filename != NULL, "Generated log filename should be available");
        if (fileInfo3->filename != NULL) {
            TEST_ASSERT(os_File_Exists(fileInfo3->filename), "Generated log file should exist");
            TEST_ASSERT(strstr(fileInfo3->filename, ".txt") != NULL, "File should have .txt extension");
        }
    }
    free_Secure_File_Info(&fileInfo3);

    // Test with pre-created file
    FILE* f = fopen("testfile.bin", "wb");
    TEST_ASSERT(f != NULL, "File should open for existing log-file test setup");
    if (f == NULL) {
        return;
    }
    fclose(f);
    secureFileInfo* fileInfo4 = NULL;
    result = create_And_Open_Secure_Log_File("testfile", strlen("testfile"), &fileInfo4, NAMING_SERIAL_NUMBER_ONLY, NULL, 0, NULL, 0, ".bin", 4);
    TEST_ASSERT(result == FAILURE, "Function should fail when file already exists");
    free_Secure_File_Info(&fileInfo4);
}

static void test_secure_fgetc(void) {
    const char* filename = "test_secure_fgetc.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for fgetc test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    TEST_ASSERT(fileInfo->isValid, "secure_Open_File should return valid file info");

    // A null output pointer is rejected without consuming input.
    int byte = 0;
    int* nullableByte = M_NULLPTR;
    eSecureFileError result = secure_fgetc(fileInfo, nullableByte);
    TEST_ASSERT(result == SEC_FILE_INVALID_PARAMETER, "secure_fgetc should reject a null output pointer");
    result = secure_fgetc(fileInfo, &byte);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgetc should succeed");
    TEST_ASSERT(byte == 'h', "secure_fgetc should return the first byte 'h'");
    result = secure_fgetc(fileInfo, &byte);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgetc should succeed");
    TEST_ASSERT(byte == 'e', "secure_fgetc should return the second byte 'e'");

    // Seek to end of file, then fgetc -> SEC_FILE_END_OF_FILE_REACHED and *byte unchanged
    (void)secure_Seek_File(fileInfo, 5, SEEK_SET);
    const int sentinel = -12345;
    byte = sentinel;
    result = secure_fgetc(fileInfo, &byte);
    TEST_ASSERT(result == SEC_FILE_END_OF_FILE_REACHED, "secure_fgetc should return end of file error at end of file");
    TEST_ASSERT(byte == sentinel, "secure_fgetc should not modify *byte on failure");

    // Closed-stream state
    fileInfo->error = SEC_FILE_FAILURE_CLOSING_FILE;
    result = secure_fgetc(fileInfo, &byte);
    TEST_ASSERT(result == SEC_FILE_FAILURE_CLOSING_FILE, "secure_fgetc should return failure closing file error if fileInfo is in that state");
    free_Secure_File_Info(&fileInfo);

    // NULL fileInfo
    result = secure_fgetc(NULL, &byte);
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_fgetc should return invalid secure file error when fileInfo is NULL");
}

static void test_secure_fgets(void) {
    const char* filename = "test_secure_fgets.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for fgets test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "hello\nworld\n");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");

    // fgets retains the newline when it reads one.
    char line[16] = {0};
    eSecureFileError result = secure_fgets(fileInfo, line, sizeof(line));
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgets should succeed reading a full line");
    TEST_ASSERT(strcmp(line, "hello\n") == 0, "secure_fgets should retain the newline in the first line");

    // Read the second line
    memset(line, 0, sizeof(line));
    result = secure_fgets(fileInfo, line, sizeof(line));
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgets should succeed reading the second line");
    TEST_ASSERT(strcmp(line, "world\n") == 0, "secure_fgets should retain the newline in the second line");

    // At end of file now: nothing readable -> SEC_FILE_END_OF_FILE_REACHED
    memset(line, 0, sizeof(line));
    line[0] = (char)0xAB;
    result = secure_fgets(fileInfo, line, sizeof(line));
    TEST_ASSERT(result == SEC_FILE_END_OF_FILE_REACHED, "secure_fgets should return end of file error when nothing can be read");
    TEST_ASSERT(line[0] == 0, "secure_fgets should NUL-terminate the buffer on failure");
    free_Secure_File_Info(&fileInfo);

    // Partial line (no trailing newline) is still success as long as >= 1 byte read
    const char* partialFilename = "test_secure_fgets_partial.txt";
    f = fopen(partialFilename, "w");
    TEST_ASSERT(f != NULL, "File should open for partial-line test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "partial");
    fclose(f);
    secureFileInfo* partialFileInfo = secure_Open_File(partialFilename, "r", NULL, NULL, NULL);
    memset(line, 0, sizeof(line));
    result = secure_fgets(partialFileInfo, line, sizeof(line));
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgets should succeed reading a partial line at end of file");
    TEST_ASSERT(strcmp(line, "partial") == 0, "secure_fgets should read the partial line 'partial'");
    free_Secure_File_Info(&partialFileInfo);

    // size = 1: write a NUL terminator without consuming input.
    secureFileInfo* tinyFileInfo = secure_Open_File(partialFilename, "r", NULL, NULL, NULL);
    char tiny[1] = {(char)0xAB};
    result = secure_fgets(tinyFileInfo, tiny, sizeof(tiny));
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgets should succeed with a size-1 buffer");
    TEST_ASSERT(tiny[0] == '\0', "secure_fgets should NUL-terminate a size-1 buffer");
    char afterTiny[16] = {0};
    result = secure_fgets(tinyFileInfo, afterTiny, sizeof(afterTiny));
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgets should still read after a size-1 call");
    TEST_ASSERT(strcmp(afterTiny, "partial") == 0, "a size-1 call should not consume input");
    free_Secure_File_Info(&tinyFileInfo);

    // NULL buffer -> SEC_FILE_INVALID_PARAMETER
    secureFileInfo* nullBufferInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    result = secure_fgets(nullBufferInfo, NULL, sizeof(line));
    TEST_ASSERT(result == SEC_FILE_INVALID_PARAMETER, "secure_fgets should return invalid parameter error when buffer is NULL");
    free_Secure_File_Info(&nullBufferInfo);

    // size = 0 -> SEC_FILE_INVALID_PARAMETER
    secureFileInfo* zeroSizeInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    result = secure_fgets(zeroSizeInfo, line, 0);
    TEST_ASSERT(result == SEC_FILE_INVALID_PARAMETER, "secure_fgets should return invalid parameter error when size is 0");
    free_Secure_File_Info(&zeroSizeInfo);
}

static void test_secure_fputs(void) {
    const char* filename = "test_secure_fputs.txt";

    // Write a string, then read it back to verify
    secureFileInfo* fileInfo = secure_Open_File(filename, "w", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    eSecureFileError result = secure_fputs(fileInfo, "hello");
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fputs should succeed");
    (void)secure_Flush_File(fileInfo);
    free_Secure_File_Info(&fileInfo);

    secureFileInfo* readInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    char buffer[10] = {0};
    size_t numberRead = 0;
    result = secure_Read_File(readInfo, buffer, sizeof(buffer), 1, 5, &numberRead);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_Read_File should succeed reading back the written string");
    TEST_ASSERT(strcmp(buffer, "hello") == 0, "File should contain 'hello'");
    free_Secure_File_Info(&readInfo);

    // Writing to a read-only file -> SEC_FILE_READ_WRITE_ERROR
    secureFileInfo* readOnlyInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    result = secure_fputs(readOnlyInfo, "hello");
    TEST_ASSERT(result == SEC_FILE_READ_WRITE_ERROR, "secure_fputs should return read/write error when writing to a read-only file");
    free_Secure_File_Info(&readOnlyInfo);

    // NULL string
    secureFileInfo* nullStringInfo = secure_Open_File(filename, "w", NULL, NULL, NULL);
    result = secure_fputs(nullStringInfo, NULL);
    TEST_ASSERT(result == SEC_FILE_INVALID_PARAMETER,
                 "secure_fputs should return invalid parameter error when str is NULL");
    free_Secure_File_Info(&nullStringInfo);

    // NULL fileInfo
    result = secure_fputs(NULL, "hello");
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_fputs should return invalid secure file error when fileInfo is NULL");
}

static void test_secure_fputc(void) {
    const char* filename = "test_secure_fputc.txt";

    // Write a byte, then read it back to verify
    secureFileInfo* fileInfo = secure_Open_File(filename, "w", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");
    eSecureFileError result = secure_fputc(fileInfo, 'x');
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fputc should succeed");
    (void)secure_Flush_File(fileInfo);
    free_Secure_File_Info(&fileInfo);

    secureFileInfo* readInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    int byte = 0;
    result = secure_fgetc(readInfo, &byte);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgetc should succeed reading back the written byte");
    TEST_ASSERT(byte == 'x', "File should contain 'x'");
    free_Secure_File_Info(&readInfo);

    // Writing to a read-only file -> SEC_FILE_READ_WRITE_ERROR
    secureFileInfo* readOnlyInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    result = secure_fputc(readOnlyInfo, 'x');
    TEST_ASSERT(result == SEC_FILE_READ_WRITE_ERROR, "secure_fputc should return read/write error when writing to a read-only file");
    free_Secure_File_Info(&readOnlyInfo);

    // NULL fileInfo
    result = secure_fputc(NULL, 'x');
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_fputc should return invalid secure file error when fileInfo is NULL");
}

static void test_secure_ungetc(void) {
    const char* filename = "test_secure_ungetc.txt";
    FILE* f = fopen(filename, "w");
    TEST_ASSERT(f != NULL, "File should open for ungetc test setup");
    if (f == NULL) {
        return;
    }
    fprintf(f, "he");
    fclose(f);

    secureFileInfo* fileInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    TEST_ASSERT(fileInfo != NULL, "secure_Open_File should return a valid pointer");

    // Read 'h', push it back, and read it again
    int byte = 0;
    eSecureFileError result = secure_fgetc(fileInfo, &byte);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgetc should succeed");
    TEST_ASSERT(byte == 'h', "secure_fgetc should return the first byte 'h'");
    result = secure_ungetc(fileInfo, 'h');
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_ungetc should succeed");
    result = secure_fgetc(fileInfo, &byte);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgetc should succeed after ungetc");
    TEST_ASSERT(byte == 'h', "secure_fgetc should return the pushed back byte 'h'");
    result = secure_fgetc(fileInfo, &byte);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgetc should succeed");
    TEST_ASSERT(byte == 'e', "secure_fgetc should continue with the next byte 'e' after ungetc");

    // c == EOF -> SEC_FILE_INVALID_PARAMETER, stream untouched
    result = secure_ungetc(fileInfo, EOF);
    TEST_ASSERT(result == SEC_FILE_INVALID_PARAMETER, "secure_ungetc should return invalid parameter error when c is EOF");

    // Input pushback is valid on a read-only stream.
    secureFileInfo* readOnlyInfo = secure_Open_File(filename, "r", NULL, NULL, NULL);
    result = secure_fgetc(readOnlyInfo, &byte);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgetc should succeed on the read-only file");
    result = secure_ungetc(readOnlyInfo, byte);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_ungetc should succeed on a read-only input stream");
    int pushedBackByte = 0;
    result = secure_fgetc(readOnlyInfo, &pushedBackByte);
    TEST_ASSERT(result == SEC_FILE_SUCCESS, "secure_fgetc should read the pushed-back byte");
    TEST_ASSERT(pushedBackByte == byte, "secure_ungetc should push back the same byte");
    free_Secure_File_Info(&readOnlyInfo);

    // NULL fileInfo
    result = secure_ungetc(NULL, 'h');
    TEST_ASSERT(result == SEC_FILE_INVALID_SECURE_FILE, "secure_ungetc should return invalid secure file error when fileInfo is NULL");
    free_Secure_File_Info(&fileInfo);
}

void run_secure_file_tests(void) {
    test_compare_File_Unique_ID();
    // test_os_Get_File_Unique_Identifying_Information();
    test_os_Is_Directory_Secure();
    test_free_File_Attributes();
    test_os_Get_File_Attributes_By_Name();
    test_os_Get_File_Attributes_By_File();
    test_free_Secure_File_Info();
    test_secure_Open_File();
    test_secure_Close_File();
    test_secure_Read_File();
    test_secure_Write_File();
    test_secure_fgetc();
    test_secure_fgets();
    test_secure_fputs();
    test_secure_fputc();
    test_secure_ungetc();
    test_secure_Seek_File();
    test_secure_Rewind_File();
    test_secure_Tell_File();
    test_secure_Remove_File();
    test_secure_Delete_File_By_Name();
    test_secure_Flush_File();
    test_secure_GetPos_File();
    test_secure_SetPos_File();
    test_secure_vfprintf_File();
    test_secure_fprintf_File();
    test_os_Directory_Exists();
    test_os_File_Exists();
    test_os_Create_Directory();
    test_os_Create_Secure_Directory();
    test_get_Full_Path();
    test_replace_File_Name_In_Path();
    test_os_Get_File_Size();
    #if defined(_WIN32)
    test_exact_Compare_SIDS_And_DACL_Strings();
    #endif
    test_generate_Log_Name();
    test_create_And_Open_Secure_Log_File();
}
#endif
