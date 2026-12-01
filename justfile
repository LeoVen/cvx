cc := "gcc"
cflags := "-I . -Wall -Wextra -Wpedantic -ggdb -fsanitize=address,undefined -std=c2x"
# must match the compiler: Apple clang needs llvm-cov, gcc needs its own gcov
gcov := if os() == "macos" { "xcrun llvm-cov gcov" } else { "gcov" }

format:
	find cvx tests -type f \( -name "*.h" -o -name "*.c" \) -not -path "*/generated/*" | xargs clang-format --style=file:./.clang-format --verbose -i

# setup clangd: compile_commands.json for the templates, using the fallback placeholders
setup:
	mkdir -p build
	bear -o build/compile_commands.json -- sh -c 'for f in cvx/templates/*.c; do {{cc}} {{cflags}} -DCVX_ENABLE_FALLBACK -fsyntax-only "$f"; done; true'
	python3 cvx_generator.py --config tests/config.json --compiler {{cc}} --output build/tests/generated
	bear -a -o build/compile_commands.json -- sh -c 'for f in tests/src/*.c; do {{cc}} {{cflags}} -I tests/include -I build/tests/generated/includes -fsyntax-only "$f"; done; true'
	python3 cvx_generator.py --config benchmark/config.json --compiler {{cc}} --output build/benchmark/generated
	bear -a -o build/compile_commands.json -- sh -c 'for f in benchmark/src/*.c; do {{cc}} {{cflags}} -I benchmark/include -I build/benchmark/generated/includes -fsyntax-only "$f"; done; true'

valgrind-init:
	docker build -t cvx-valgrind -f Dockerfile.valgrind .

valgrind_build := "cmake -S . -B cmake-valgrind -DCVX_SANITIZE=OFF -DCVX_COVERAGE=OFF -DCMAKE_BUILD_TYPE=Debug && cmake --build cmake-valgrind"
valgrind_run := "valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1"

# build the tests and run one of them under valgrind, e.g.: just valgrind hamt_tests
[linux]
valgrind test_binary:
	{{valgrind_build}}
	{{valgrind_run}} cmake-valgrind/tests/{{test_binary}}

# valgrind does not run on recent macOS, so build and run inside docker
[macos]
valgrind test_binary: valgrind-init
	docker run --rm -v "$(pwd):/cvx" cvx-valgrind sh -c \
		"{{valgrind_build}} && {{valgrind_run}} cmake-valgrind/tests/{{test_binary}}"

docs: generate-docs
	doxygen docs/Doxyfile

generate-docs:
	python3 cvx_generator.py --config docs/config.json --compiler gcc
	clang-format --style=file:./.clang-format -i docs/includes/*.h docs/src/*.c

# run the container tests against the code generated from tests/config.json
test:
	cmake -S . -B cmake-build -DCVX_SANITIZE=ON
	cmake --build cmake-build
	ctest --test-dir cmake-build --output-on-failure

coverage:
	cmake -S . -B cmake-cov -DCVX_COVERAGE=ON
	cmake --build cmake-cov
	find cmake-cov -name '*.gcda' -delete
	ctest --test-dir cmake-cov --output-on-failure
	gcovr --root . --gcov-executable "{{gcov}}" --filter cmake-cov/tests/generated/src/ --html-details cmake-cov/coverage.html

benchmark bench_binary:
	cmake -S . -B cmake-bench -DCVX_BENCH=ON
	cmake --build cmake-bench
	time ./cmake-bench/benchmark/{{bench_binary}}

