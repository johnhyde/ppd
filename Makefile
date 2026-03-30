# Platform: host (default) or daisy
# Usage: make PLATFORM=daisy
PLATFORM ?= host

CMSIS_DSP := deps/cmsis-dsp
BUILD     := build/$(PLATFORM)

ifeq ($(PLATFORM),daisy)
  CC       := arm-none-eabi-gcc
  CXX      := arm-none-eabi-g++
  AR       := arm-none-eabi-ar
  ARCH     := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
  DEFS     := -DARM_MATH_CM7 -DDISABLEFLOAT16
  APP_SRCS := analyze.cpp
  TARGET   := $(BUILD)/libanalyze.a
else
  CC       := cc
  CXX      := c++
  AR       := ar
  ARCH     :=
  DEFS     := -DDISABLEFLOAT16
  APP_SRCS := analyze.cpp analyze_wav.cpp
  TARGET   := analyze_wav
endif

CFLAGS   := -O2 $(ARCH) $(DEFS) -I$(CMSIS_DSP)/Include -I$(CMSIS_DSP)/PrivateInclude
CXXFLAGS := $(CFLAGS) -std=c++17

CMSIS_TF  := $(CMSIS_DSP)/Source/TransformFunctions
CMSIS_CT  := $(CMSIS_DSP)/Source/CommonTables

CMSIS_SRCS := \
    $(CMSIS_CT)/arm_common_tables_f32_rfft.c \
    $(CMSIS_CT)/arm_const_structs.c \
    $(CMSIS_TF)/arm_bitreversal.c \
    $(CMSIS_TF)/arm_bitreversal2.c \
    $(CMSIS_TF)/arm_cfft_f32.c \
    $(CMSIS_TF)/arm_cfft_init_f32.c \
    $(CMSIS_TF)/arm_cfft_radix2_f32.c \
    $(CMSIS_TF)/arm_cfft_radix4_f32.c \
    $(CMSIS_TF)/arm_cfft_radix8_f32.c \
    $(CMSIS_TF)/arm_rfft_fast_f32.c \
    $(CMSIS_TF)/arm_rfft_fast_init_f32.c

CMSIS_OBJS := $(patsubst %.c,$(BUILD)/%.o,$(CMSIS_SRCS))
APP_OBJS   := $(patsubst %.cpp,$(BUILD)/%.o,$(APP_SRCS))

.PHONY: all clean

all: $(TARGET)

ifeq ($(PLATFORM),daisy)
$(TARGET): $(APP_OBJS) $(CMSIS_OBJS)
	$(AR) rcs $@ $^
else
$(TARGET): $(APP_OBJS) $(CMSIS_OBJS)
	$(CXX) $^ -o $@
endif

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf build analyze_wav
