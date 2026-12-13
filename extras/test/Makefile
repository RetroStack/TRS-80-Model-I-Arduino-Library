# Native (host) tests. Run with: make -C extras/test
# Under the sanitizers:          make -C extras/test SANITIZE=1
# The draw-call trace:           make -C extras/test trace
#
# These compile the hardware-independent parts of the library with a normal
# host compiler and actually execute them, which the AVR build cannot do.
#
# One compiler run builds a test from all of its sources. A second run with
# -MM -MP writes a .d file that lists the headers of every one of them, and the
# -include below feeds those back as prerequisites, so a change to a header in
# src/ forces a rebuild. Without it make only watched the .cpp files, and a
# header change left a stale binary that still ran and still reported a pass.
# -MMD in the first run cannot do this for a test with several sources: each
# source writes the same .d file, and the last one is all that is left.
#
# The recipes filter $^ down to %.cpp because those .d prerequisites otherwise
# land on the command line as extra inputs, which the compiler rejects with
# "cannot specify -o when generating multiple output files".

# Flags given to make, as `make CXXFLAGS=-O2` or from the environment, take the
# place of the warnings alone. The include paths and the language standard are
# added to whatever came in: the paths in front, so that the stubs are found
# before a header of the same name elsewhere, and the standard behind, where it
# is the one that counts.
CXXFLAGS ?= -Wall -Wextra
override CPPFLAGS := -I ../../src -I stub $(CPPFLAGS)
override CXXFLAGS += -std=c++11

# SANITIZE=1 builds every test with AddressSanitizer and
# UndefinedBehaviorSanitizer. Undefined behavior ends the test with a failure,
# where it would otherwise print a line and carry on to a pass, and -g puts
# file and line into a report.
ifeq ($(SANITIZE),1)
SANFLAGS := -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
endif

TESTS := test_RenderManager test_utils test_version test_SDCard test_UITheme test_hardware test_input test_loggers test_text test_screens

# Build $@ from the sources given, then write its .d file from the same sources
define build
$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SANFLAGS) -o $@ $(1)
$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SANFLAGS) -MM -MP -MT $@ $(1) > $@.d
endef

# A test whose .d file could not be written does not stay behind as up to date
.DELETE_ON_ERROR:

# Every test is run, also behind one that failed: a run shows all that is
# wrong, not the first of it. The tests that failed are named at the end, and
# make fails when there is one.
.PHONY: all clean trace FORCE
all: $(TESTS)
	@failed=""; \
	for t in $(TESTS); do echo "--- $$t"; ./$$t || failed="$$failed $$t"; done; \
	if [ -n "$$failed" ]; then echo "--- failed:$$failed"; exit 1; fi

test_RenderManager: test_RenderManager.cpp ../../src/RenderManager.cpp
	$(call build,$(filter %.cpp,$^))

# utils.cpp reports skipped allocation lines through a logger, whose
# formatter is in ILogger.cpp; every suite that builds utils.cpp links it.
test_utils: test_utils.cpp ../../src/utils.cpp ../../src/ILogger.cpp
	$(call build,$(filter %.cpp,$^))

# library.properties, the issue forms and CHANGELOG.md are prerequisites so
# that a version bump in any of them reruns the comparison; they are not
# compiler inputs, and the filter drops them. The forms are every .yml or
# .yaml file of .github/ISSUE_TEMPLATE but config.yml, as test_version.cpp
# finds them.
ISSUE_FORMS := $(sort $(filter-out %/config.yml %/config.yaml,$(wildcard ../../.github/ISSUE_TEMPLATE/*.yml ../../.github/ISSUE_TEMPLATE/*.yaml)))
test_version: test_version.cpp ../../library.properties $(ISSUE_FORMS) ../../CHANGELOG.md
	$(call build,$(filter %.cpp,$^))

# SDCard.cpp is built against stub/SD.h; the test supplies the card behind it.
# FlashBuffer copies the path of openF().
test_SDCard: test_SDCard.cpp ../../src/SDCard.cpp ../../src/FlashBuffer.cpp
	$(call build,$(filter %.cpp,$^))

# utils.cpp supplies the luminance the palette is judged by.
test_UITheme: test_UITheme.cpp ../../src/utils.cpp ../../src/ILogger.cpp
	$(call build,$(filter %.cpp,$^))

# The helpers of the hardware classes live in utils.cpp as well. The test
# includes a .cpp among others, KeyboardChangeIterator.cpp, which the .d file
# then lists and which cannot be compiled by itself here: the sources are one
# list, for the prerequisites and for the compiler, instead of being filtered
# from the prerequisites.
HARDWARE_SRC := ../../src/utils.cpp ../../src/ILogger.cpp test_hardware.cpp
test_hardware: $(HARDWARE_SRC)
	$(call build,$(HARDWARE_SRC))

# The kernel takes pin levels, stick readings and the time as plain values.
test_input: test_input.cpp ../../src/InputKernel.cpp
	$(call build,$(filter %.cpp,$^))

# The loggers are built against stub/Print.h and stub/SD.h. The test supplies
# the serial port and the card, and includes SerialLogger.cpp and
# SDCardLogger.cpp itself, below that port, so its sources are one list as
# above.
LOGGERS_SRC := ../../src/CompositeLogger.cpp ../../src/ILogger.cpp ../../src/SDCard.cpp ../../src/FlashBuffer.cpp ../../src/utils.cpp test_loggers.cpp
test_loggers: $(LOGGERS_SRC)
	$(call build,$(LOGGERS_SRC))

# The helpers that write or carry text are in utils.cpp like the others;
# FlashBuffer has a file of its own.
test_text: test_text.cpp ../../src/utils.cpp ../../src/ILogger.cpp ../../src/FlashBuffer.cpp
	$(call build,$(filter %.cpp,$^))

# M1Shield and the screens run on the board of stub/FakeShield.cpp, which
# defines the pins, the clock and the SD library that the stubs declare.
# Model1.cpp stays off the host: stub/Model1Stub.cpp answers what M1Shield
# asks of it.
SCREENS_SRC := test_screens.cpp test_screens_flow.cpp test_screens_lists.cpp test_screens_viewers.cpp test_screens_trace.cpp stub/FakeShield.cpp stub/Model1Stub.cpp \
	$(addprefix ../../src/,M1Shield.cpp Screen.cpp ContentScreen.cpp MenuScreen.cpp ButtonScreen.cpp ConsoleScreen.cpp LoggerScreen.cpp \
	FileBrowser.cpp TextFileViewer.cpp BinaryFileViewer.cpp InputKernel.cpp RenderManager.cpp DisplayRenderTarget.cpp SDCard.cpp ILogger.cpp \
	FlashBuffer.cpp NullGFX.cpp utils.cpp)
test_screens: $(SCREENS_SRC)
	$(call build,$(SCREENS_SRC))

# The draw-call trace of the screen layer: every call the displays record in
# the fixed scenarios of test_screens_trace.cpp. A commit that is to change
# no behaviour leaves it as it was; README.md says how to compare two. A run
# that fails leaves no trace behind, by .DELETE_ON_ERROR.
trace: screens.trace

screens.trace: test_screens
	./test_screens --trace > $@

# make does not see the flags a binary was built with. build.flags holds the
# compiler and its flags and is written again only when they differ, so that
# `make SANITIZE=1` after a plain build builds every test again instead of
# running the binaries that are there without a sanitizer, and the other way
# round.
BUILD_FLAGS := $(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SANFLAGS)
build.flags: FORCE
	@echo '$(BUILD_FLAGS)' | cmp -s - $@ || echo '$(BUILD_FLAGS)' > $@

$(TESTS): build.flags

-include $(TESTS:=.d)

# clang on macOS leaves a .dSYM folder beside a binary it built with -g
clean:
	rm -f $(TESTS) $(TESTS:=.d) build.flags screens.trace
	rm -rf $(TESTS:=.dSYM)
