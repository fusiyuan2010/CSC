OPT ?= -O3
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -Wimplicit-fallthrough -fPIC $(OPT) $(DEBUG) $(TEST)
CPPFLAGS += -D_FILE_OFFSET_BITS=64 -Ilibcsc -Iarchiver
CLANG_FORMAT ?= $(if $(filter Darwin,$(shell uname)),xcrun clang-format,clang-format)

DEC_OBJS = libcsc/csc_dec.o libcsc/csc_memio.o libcsc/csc_filters.o libcsc/csc_default_alloc.o
LIB_OBJS = $(DEC_OBJS) libcsc/csc_analyzer.o libcsc/csc_encoder_main.o libcsc/csc_coder.o \
           libcsc/csc_lz.o libcsc/csc_enc.o libcsc/csc_model.o libcsc/csc_profiler.o libcsc/csc_mf.o
ARC_OBJS = archiver/csarc.o archiver/csa_indexpack.o archiver/csa_worker.o archiver/csa_file.o \
           archiver/csa_adler32.o archiver/csa_common.o archiver/csa_progress.o
SOURCES = $(wildcard archiver/*.cpp libcsc/*.cpp others/*.cpp tests/*.cpp)
HEADERS = $(wildcard archiver/*.h libcsc/*.h)

all: libcsc.a csc decomp csarc

csc: libcsc/csc.o libcsc.a
	$(CXX) $(CXXFLAGS) -o $@ $^

decomp: libcsc/decomp.o $(DEC_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

csarc: $(ARC_OBJS) libcsc.a
	$(CXX) $(CXXFLAGS) -o $@ $^ -pthread

libcsc.a: $(LIB_OBJS)
	$(AR) rcs $@ $^

%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c -o $@ $<

clean:
	rm -f archiver/*.o archiver/*.d libcsc/*.o libcsc/*.d libcsc.a csc decomp csarc tests/blocks

tests/blocks: tests/blocks.cpp libcsc.a
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -UNDEBUG -o $@ $^

test: all tests/blocks
	./tests/blocks
	./test.sh

format:
	$(CLANG_FORMAT) -i $(SOURCES) $(HEADERS)

lint:
	$(CLANG_FORMAT) --dry-run --Werror $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Werror -fsyntax-only $(SOURCES)
	sh -n test.sh
	python3 -c 'import ast, pathlib; ast.parse(pathlib.Path("bench.py").read_text())'

rebuild: clean
	$(MAKE) all

-include $(wildcard archiver/*.d libcsc/*.d)
.PHONY: all clean rebuild test format lint
