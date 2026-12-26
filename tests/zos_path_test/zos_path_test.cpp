/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include <string.h>
#include <string>
#include "test_common.h"
#include "zos_test_common.h"
#include "zos_path.h"

s32 test_path_text()
{
    std::string out;
    ASSERT_TEST(zos_path::normalize("", out) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_path::normalize("a//b/./c/../d", out) == zos_status::kOk);
    ASSERT_TEST(out == "a/b/d");
    ASSERT_TEST(zos_path::normalize("a/../../b", out) == zos_status::kOk);
    ASSERT_TEST(out == "../b");
    ASSERT_TEST(zos_path::normalize("/../a", out) == zos_status::kOk);
    ASSERT_TEST(out == "/a");
    ASSERT_TEST(zos_path::normalize("/", out) == zos_status::kOk);
    ASSERT_TEST(out == "/");
    ASSERT_TEST(zos_path::normalize("./", out) == zos_status::kOk);
    ASSERT_TEST(out == ".");
    ASSERT_TEST(zos_path::normalize("a/b/", out) == zos_status::kOk);
    ASSERT_TEST(out == "a/b");

#if defined(_WIN32)
    ASSERT_TEST(zos_path::normalize("C:\\a\\..\\b", out) == zos_status::kOk);
    ASSERT_TEST(out == "C:/b");
    ASSERT_TEST(zos_path::normalize("C:/", out) == zos_status::kOk);
    ASSERT_TEST(out == "C:/");
    ASSERT_TEST(zos_path::normalize("\\\\server\\share\\a\\..\\b", out) == zos_status::kOk);
    ASSERT_TEST(out == "//server/share/b");
#endif

    ASSERT_TEST(zos_path::join("a", "b", out) == zos_status::kOk);
    ASSERT_TEST(out == "a/b");
    ASSERT_TEST(zos_path::join("a/", "b", out) == zos_status::kOk);
    ASSERT_TEST(out == "a/b");
    ASSERT_TEST(zos_path::join("", "b", out) == zos_status::kOk);
    ASSERT_TEST(out == "b");
    ASSERT_TEST(zos_path::join("a", "", out) == zos_status::kOk);
    ASSERT_TEST(out == "a");

    ASSERT_TEST(zos_path::basename("", out) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_path::basename("/a/b/", out) == zos_status::kOk);
    ASSERT_TEST(out == "b");
    ASSERT_TEST(zos_path::basename("/", out) == zos_status::kOk);
    ASSERT_TEST(out == "/");
    char raw[32];
    ASSERT_TEST(zos_path::basename("/a/b/", raw, sizeof(raw)) == zos_status::kOk);
    ASSERT_TEST(strcmp(raw, "b") == 0);
    ASSERT_TEST(zos_path::basename("/a/b/", raw, 1) == zos_status::kBufferTooSmall);
    ASSERT_TEST(zos_path::dirname("", out) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_path::dirname("a/b", out) == zos_status::kOk);
    ASSERT_TEST(out == "a");
    ASSERT_TEST(zos_path::dirname("/a", out) == zos_status::kOk);
    ASSERT_TEST(out == "/");
    ASSERT_TEST(zos_path::dirname("a", out) == zos_status::kOk);
    ASSERT_TEST(out == ".");

#if defined(_WIN32)
    ASSERT_TEST(zos_path::basename("C:\\a\\b.txt", out) == zos_status::kOk);
    ASSERT_TEST(out == "b.txt");
    ASSERT_TEST(zos_path::dirname("C:/a/b.txt", out) == zos_status::kOk);
    ASSERT_TEST(out == "C:/a");
    ASSERT_TEST(zos_path::dirname("C:/b.txt", out) == zos_status::kOk);
    ASSERT_TEST(out == "C:/");
#endif
    return 0;
}

s32 test_path_filesystem()
{
    std::string executable_path;
    ASSERT_TEST(zos_path::executable_path(executable_path) == zos_status::kOk);
    std::string executable_dir;
    ASSERT_TEST(zos_path::dirname(executable_path, executable_dir) == zos_status::kOk);
    std::string base = executable_dir + "/" + zos_test_temp_name("zos_path_tmp");
    std::string subdir = base + "/sub";
    std::string file_path = base + "/file.txt";
    std::string link_dir = base + "/linkdir";
    std::string link_file = base + "/linkfile";

    zos_test_remove_link(link_file);
    zos_test_remove_file(file_path);
    zos_test_remove_link(link_dir);
    zos_test_remove_dir(subdir);
    zos_test_remove_dir(base);

    ASSERT_TEST(zos_test_create_dir(base));
    ASSERT_TEST(zos_test_create_dir(subdir));
    ASSERT_TEST(zos_test_write_file(file_path, "zos-path-test"));

    zos_path::attributes info;
    ASSERT_TEST(zos_path::query("", info) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_path::query(file_path, info) == zos_status::kOk);
    ASSERT_TEST(info.exists);
    ASSERT_TEST(info.is_file);
    ASSERT_TEST(!info.is_directory);
    ASSERT_TEST(!info.is_symlink);

    ASSERT_TEST(zos_path::query(subdir, info) == zos_status::kOk);
    ASSERT_TEST(info.exists);
    ASSERT_TEST(!info.is_file);
    ASSERT_TEST(info.is_directory);
    ASSERT_TEST(!info.is_symlink);

    ASSERT_TEST(zos_path::query(base + "/missing", info) == zos_status::kOk);
    ASSERT_TEST(!info.exists);
    ASSERT_TEST(!info.is_file);
    ASSERT_TEST(!info.is_directory);

    bool value = true;
    ASSERT_TEST(zos_path::exists(file_path, value) == zos_status::kOk);
    ASSERT_TEST(value);
    ASSERT_TEST(zos_path::is_file(file_path, value) == zos_status::kOk);
    ASSERT_TEST(value);
    ASSERT_TEST(zos_path::is_dir(file_path, value) == zos_status::kOk);
    ASSERT_TEST(!value);
    ASSERT_TEST(zos_path::is_dir(subdir, value) == zos_status::kOk);
    ASSERT_TEST(value);

    std::string executable;
    ASSERT_TEST(zos_path::executable_path(executable) == zos_status::kOk);
    ASSERT_TEST(!executable.empty());
    ASSERT_TEST(zos_path::is_file(executable, value) == zos_status::kOk);
    ASSERT_TEST(value);
    char executable_raw[4096];
    ASSERT_TEST(zos_path::executable_path(executable_raw, sizeof(executable_raw)) == zos_status::kOk);
    ASSERT_TEST(strcmp(executable_raw, executable.c_str()) == 0);
    ASSERT_TEST(zos_path::executable_path(executable_raw, 2) == zos_status::kBufferTooSmall);

    zos_path::link_kind kind = zos_path::kLinkSymbolic;
    ASSERT_TEST(zos_path::create_link("sub", link_dir, true, kind) == zos_status::kOk);
    ASSERT_TEST(kind == zos_path::kLinkSymbolic || kind == zos_path::kLinkJunction);
    ASSERT_TEST(zos_path::is_dir(link_dir, value) == zos_status::kOk);
    ASSERT_TEST(value);
    ASSERT_TEST(zos_path::is_symlink(link_dir, value) == zos_status::kOk);
    ASSERT_TEST(value);
    std::string target;
    ASSERT_TEST(zos_path::read_link(link_dir, target) == zos_status::kOk);
    std::string target_name;
    ASSERT_TEST(zos_path::basename(target, target_name) == zos_status::kOk);
    ASSERT_TEST(target_name == "sub");
    zos_path::link_kind duplicate_kind = zos_path::kLinkSymbolic;
    ASSERT_TEST(zos_path::create_link(subdir, link_dir, true, duplicate_kind) == zos_status::kAlreadyExists);

    ASSERT_TEST(zos_path::read_link(file_path, target) == zos_status::kInvalidArgument);

    zos_path::link_kind file_kind = zos_path::kLinkSymbolic;
    s32 file_link_ret = zos_path::create_link("file.txt", link_file, false, file_kind);
    ASSERT_TEST(file_link_ret == zos_status::kOk || file_link_ret == zos_status::kPermissionDenied ||
                file_link_ret == zos_status::kNotSupported);
    if (file_link_ret == zos_status::kOk)
    {
        ASSERT_TEST(zos_path::is_file(link_file, value) == zos_status::kOk);
        ASSERT_TEST(value);
        ASSERT_TEST(zos_path::read_link(link_file, target) == zos_status::kOk);
    }

    zos_test_remove_link(link_file);
    zos_test_remove_file(file_path);
    zos_test_remove_link(link_dir);
    zos_test_remove_dir(subdir);
    zos_test_remove_dir(base);
    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_path_text() == 0);
    ASSERT_TEST(test_path_filesystem() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
