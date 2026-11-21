# Native (host) tests. Run with: make -C extras/test
#
# These compile the hardware-independent parts of the library with a normal
# host compiler and actually execute them, which the AVR build cannot do.
#
# -MMD -MP emits a .d file per binary listing every header it pulled in, and the
# -include below feeds those back as prerequisites, so a change to a header in
# src/ forces a rebuild. Without it make only watched the .cpp files, and a
# header change left a stale binary that still ran and still reported a pass.
#
# The recipes filter $^ down to %.cpp because those .d prerequisites otherwise
# land on the command line as extra inputs, which the compiler rejects with
# "cannot specify -o when generating multiple output files".

CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -I ../../src -I stub
DEPFLAGS := -MMD -MP

TESTS := test_RenderManager test_utils test_version test_SDCard test_UITheme test_hardware test_input test_loggers

.PHONY: all clean
all: $(TESTS)
	@for t in $(TESTS); do echo "--- $$t"; ./$$t || exit 1; done

test_RenderManager: test_RenderManager.cpp ../../src/RenderManager.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -o $@ $(filter %.cpp,$^)

test_utils: test_utils.cpp ../../src/utils.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -o $@ $(filter %.cpp,$^)

# library.properties is a prerequisite so that a version bump there reruns the
# comparison; it is not a compiler input, and the filter drops it.
test_version: test_version.cpp ../../library.properties
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -o $@ $(filter %.cpp,$^)

# SDCard.cpp is built against stub/SD.h; the test supplies the card behind it.
test_SDCard: test_SDCard.cpp ../../src/SDCard.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -o $@ $(filter %.cpp,$^)

# utils.cpp supplies the luminance the palette is judged by.
test_UITheme: test_UITheme.cpp ../../src/utils.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -o $@ $(filter %.cpp,$^)

# The helpers of the hardware classes live in utils.cpp as well. The test is
# the last source, so that the .d file lists what it includes. That is a .cpp
# among others, KeyboardChangeIterator.cpp, which cannot be compiled by itself
# here: the two sources are named instead of filtered from the prerequisites.
test_hardware: ../../src/utils.cpp test_hardware.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -o $@ ../../src/utils.cpp test_hardware.cpp

# The kernel takes pin levels, stick readings and the time as plain values.
test_input: test_input.cpp ../../src/InputKernel.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -o $@ $(filter %.cpp,$^)

# The loggers are built against stub/Print.h and stub/SD.h. The test supplies
# the serial port and the card, and includes SerialLogger.cpp and
# SDCardLogger.cpp itself, below that port. It is the last source, as above.
test_loggers: ../../src/CompositeLogger.cpp ../../src/ILogger.cpp ../../src/SDCard.cpp ../../src/utils.cpp test_loggers.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -o $@ ../../src/CompositeLogger.cpp ../../src/ILogger.cpp ../../src/SDCard.cpp ../../src/utils.cpp test_loggers.cpp

# check.h is included by the test sources only. A binary built from several
# sources is left with a .d file that describes the last of them alone, so the
# shared harness is named here: a change to it rebuilds every test.
$(TESTS): check.h

-include $(TESTS:=.d)

clean:
	rm -f $(TESTS) $(TESTS:=.d)
