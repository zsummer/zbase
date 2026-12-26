/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include <string>
#include <vector>
#include "test_common.h"
#include "zos_test_common.h"
#include "zos_dir.h"

struct walk_state
{
    std::vector<std::string> paths;
    size_t stop_after;
};

static bool collect_walk_entry(const zos_dir::directory_entry& entry, void* context)
{
    walk_state* state = static_cast<walk_state*>(context);
    state->paths.push_back(entry.path);
    if (state->stop_after > 0 && state->paths.size() >= state->stop_after)
    {
        return false;
    }
    return true;
}

s32 test_match()
{
    bool matched = false;
    ASSERT_TEST(zos_dir::match("*.pbin", "a.pbin", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(matched);
    ASSERT_TEST(zos_dir::match("*.pbin", "a.txt", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(!matched);
    ASSERT_TEST(zos_dir::match("a?c", "abc", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(matched);
    ASSERT_TEST(zos_dir::match("a?c", "a/c", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(!matched);
    ASSERT_TEST(zos_dir::match("[a-c]*", "b.txt", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(matched);
    ASSERT_TEST(zos_dir::match("[a-c]*", "d.txt", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(!matched);
    ASSERT_TEST(zos_dir::match("[!a-c]*", "d.txt", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(matched);
    ASSERT_TEST(zos_dir::match("*", "a/b", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(!matched);
    ASSERT_TEST(zos_dir::match("*", "a/b", false, false, matched) == zos_status::kOk);
    ASSERT_TEST(matched);
    ASSERT_TEST(zos_dir::match("A*", "abc", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(!matched);
    ASSERT_TEST(zos_dir::match("A*", "abc", true, true, matched) == zos_status::kOk);
    ASSERT_TEST(matched);
    ASSERT_TEST(zos_dir::match("[abc", "abc", true, false, matched) == zos_status::kInvalidArgument);
#if defined(_WIN32)
    ASSERT_TEST(zos_dir::match("a\\*", "a/b", true, false, matched) == zos_status::kOk);
    ASSERT_TEST(matched);
#endif
    return 0;
}

s32 test_directory_operations()
{
    std::string executable_path;
    ASSERT_TEST(zos_path::executable_path(executable_path) == zos_status::kOk);
    std::string executable_dir;
    ASSERT_TEST(zos_path::dirname(executable_path, executable_dir) == zos_status::kOk);
    std::string base = executable_dir + "/" + zos_test_temp_name("zos_dir_tmp");
    std::string sub = base + "/sub";
    std::string sub2 = base + "/sub2";
    std::string link_dir = base + "/link_sub";

    zos_test_remove_link(link_dir);
    zos_test_remove_file(base + "/a.txt");
    zos_test_remove_file(base + "/b.log");
    zos_test_remove_file(base + "/c.txt");
    zos_test_remove_file(sub + "/d.txt");
    zos_test_remove_file(sub + "/e.log");
    zos_test_remove_file(sub2 + "/f.txt");
    zos_test_remove_dir(sub);
    zos_test_remove_dir(sub2);
    zos_test_remove_dir(base);

    ASSERT_TEST(zos_test_create_dir(base));
    ASSERT_TEST(zos_test_create_dir(sub));
    ASSERT_TEST(zos_test_create_dir(sub2));
    ASSERT_TEST(zos_test_write_file(base + "/a.txt", "a"));
    ASSERT_TEST(zos_test_write_file(base + "/b.log", "b"));
    ASSERT_TEST(zos_test_write_file(base + "/c.txt", "c"));
    ASSERT_TEST(zos_test_write_file(sub + "/d.txt", "d"));
    ASSERT_TEST(zos_test_write_file(sub + "/e.log", "e"));
    ASSERT_TEST(zos_test_write_file(sub2 + "/f.txt", "f"));

    std::vector<zos_dir::directory_entry> entries;
    ASSERT_TEST(zos_dir::list("", entries) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_dir::list(base + "/missing", entries) == zos_status::kNotFound);
    ASSERT_TEST(zos_dir::list(base, entries) == zos_status::kOk);
    ASSERT_TEST(entries.size() == 5);
    ASSERT_TEST(entries[0].name == "a.txt");
    ASSERT_TEST(entries[1].name == "b.log");
    ASSERT_TEST(entries[2].name == "c.txt");
    ASSERT_TEST(entries[3].name == "sub");
    ASSERT_TEST(entries[4].name == "sub2");
    ASSERT_TEST(entries[0].type == zos_dir::kEntryFile);
    ASSERT_TEST(entries[3].type == zos_dir::kEntryDirectory);
    ASSERT_TEST(entries[3].path == base + "/sub");

    std::vector<zos_dir::directory_entry> filtered;
    ASSERT_TEST(zos_dir::list_by_extension(base, ".txt", filtered) == zos_status::kOk);
    ASSERT_TEST(filtered.size() == 2);
    ASSERT_TEST(filtered[0].name == "a.txt");
    ASSERT_TEST(filtered[1].name == "c.txt");

    walk_state state;
    state.stop_after = 0;
    ASSERT_TEST(zos_dir::walk(base, true, false, ".txt", collect_walk_entry, &state) == zos_status::kOk);
    ASSERT_TEST(state.paths.size() == 4);
    ASSERT_TEST(state.paths[0] == base + "/a.txt");
    ASSERT_TEST(state.paths[1] == base + "/c.txt");
    ASSERT_TEST(state.paths[2] == base + "/sub/d.txt");
    ASSERT_TEST(state.paths[3] == base + "/sub2/f.txt");

    walk_state shallow;
    shallow.stop_after = 0;
    ASSERT_TEST(zos_dir::walk(base, false, false, ".txt", collect_walk_entry, &shallow) == zos_status::kOk);
    ASSERT_TEST(shallow.paths.size() == 2);

    walk_state limited;
    limited.stop_after = 1;
    ASSERT_TEST(zos_dir::walk(base, true, false, ".txt", collect_walk_entry, &limited) == zos_status::kOk);
    ASSERT_TEST(limited.paths.size() == 1);

    std::vector<std::string> glob_paths;
    ASSERT_TEST(zos_dir::glob(base + "/*.txt", glob_paths) == zos_status::kOk);
    ASSERT_TEST(glob_paths.size() == 2);
    ASSERT_TEST(glob_paths[0] == base + "/a.txt");
    ASSERT_TEST(glob_paths[1] == base + "/c.txt");

    ASSERT_TEST(zos_dir::glob(base + "/*/*.txt", glob_paths) == zos_status::kOk);
    ASSERT_TEST(glob_paths.size() == 2);
    ASSERT_TEST(glob_paths[0] == base + "/sub/d.txt");
    ASSERT_TEST(glob_paths[1] == base + "/sub2/f.txt");

    ASSERT_TEST(zos_dir::glob(base + "/*.xyz", glob_paths) == zos_status::kOk);
    ASSERT_TEST(glob_paths.empty());
    ASSERT_TEST(zos_dir::glob(base + "/missing/*.txt", glob_paths) == zos_status::kNotFound);
    ASSERT_TEST(zos_dir::glob(base + "/[bad", glob_paths) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_dir::glob("", glob_paths) == zos_status::kInvalidArgument);

    zos_path::link_kind kind = zos_path::kLinkSymbolic;
    ASSERT_TEST(zos_path::create_link(sub, link_dir, true, kind) == zos_status::kOk);
    ASSERT_TEST(zos_dir::list(base, entries) == zos_status::kOk);
    ASSERT_TEST(entries.size() == 6);
    bool found_link = false;
    for (size_t index = 0; index < entries.size(); ++index)
    {
        if (entries[index].name == "link_sub")
        {
            found_link = true;
            ASSERT_TEST(entries[index].type == zos_dir::kEntrySymlink);
        }
    }
    ASSERT_TEST(found_link);

    walk_state no_follow;
    no_follow.stop_after = 0;
    ASSERT_TEST(zos_dir::walk(base, true, false, ".txt", collect_walk_entry, &no_follow) == zos_status::kOk);
    ASSERT_TEST(no_follow.paths.size() == 4);

    zos_test_remove_link(link_dir);
    zos_test_remove_file(base + "/a.txt");
    zos_test_remove_file(base + "/b.log");
    zos_test_remove_file(base + "/c.txt");
    zos_test_remove_file(sub + "/d.txt");
    zos_test_remove_file(sub + "/e.log");
    zos_test_remove_file(sub2 + "/f.txt");
    zos_test_remove_dir(sub);
    zos_test_remove_dir(sub2);
    zos_test_remove_dir(base);
    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_match() == 0);
    ASSERT_TEST(test_directory_operations() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
