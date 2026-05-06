# JSON golden fixtures (cross-format matrix)

Files in this directory are used by the cross-format conversion matrix in [`tests/conversion_tests.cpp`](../../conversion_tests.cpp). **Every `.json` file you add here must also be listed in [`json_matrix_fixtures.hpp`](../../json_matrix_fixtures.hpp)** (via `jsonMatrixFixturePaths()`) so the matrix stays in sync with the filesystem.
