// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
#include <unistd.h>
static void test_press(int id){
    button(id,1,0);button(id,0,1);
    update_controls(1);
}
static void test_language(void){
    char dir[]="language-test-XXXXXX";
    assert(mkdtemp(dir)&&chdir(dir)==0);
    resume_profile();
    assert(!storage_error&&ls.v.english);
    test_press(START);assert(ls.v.play&&ls.v.english);
    test_press(START);assert(!ls.v.play&&ls.v.english);
    test_press(SELECT);assert(view==BOOK);
    test_press(A);assert(ls.v.slots==1&&view==LISTEN);
    save_profile();
    for(int english=0;english<=1;english++){
        test_press(MENU);
        for(int i=0;i<3;i++)test_press(DOWN);
        test_press(A);
        assert(view==OPTIONS&&ls.v.english==english);
        test_press(B);
        // Simulate restarting without a normal exit or another save.
        ls.v.english=!english;
        resume_profile();
        assert(!storage_error&&ls.v.english==english&&ls.v.slots==1);
    }
    assert(unlink("profile.bin")==0&&chdir("..")==0&&rmdir(dir)==0);
    puts("English default, immediate language save, restart, saves and Start OK");
}
