# stuff
Sometimes I find myself rewriting different versions of the same logic in lots of unrelated projects I work on. Here is some of that stuff.

This "library" can operate in either header-only or static/shared library mode. In header-only mode, it must be sufficient to just. Copy individual `.h` and `.inl` files that you want to use, without using the CMake script.

[fmt](https://github.com/fmtlib/fmt) is an optional dependency: if CMake finds a usable (ABI-compatible) fmt package, `mh::format` and friends are backed by fmtlib. Otherwise they fall back to a minimal built-in implementation. libcurl is also optional in compiled-library mode (controlled by `MH_STUFF_ENABLE_CURL=AUTO|ON|OFF`): when present and enabled, `mh::http` is compiled in; otherwise the rest of the compiled library builds without libcurl.

Efforts was made to reduce interdependencies between headers in the codebase. This happens although some strong interdependencies do exist for the sake of reducing code duplication (coroutine code, especially).

This library experiences a lot of API churn. No API stability is guaranteed, and none must be expected. I regularly make significant structural changes to support applications I develop with this code. This covers to save yourself from having a bad time. Only look at this library as something to base your own code off of, or expect to make modifications yourself.
