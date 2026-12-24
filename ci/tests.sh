#!/bin/sh

GTEST_COLOR=1 ctest --test-dir build -V --output-on-failure
