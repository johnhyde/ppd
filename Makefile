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

WAV_FILE := ../clean-guitar-data/bridge E2B2E3G\#3B3E4 B2 [2026-03-28 224922].wav

plot_amp: $(TARGET)
	./analyze_wav '$(WAV_FILE)' > out.csv
	gnuplot -p -e "\
		set datafile separator ','; \
		set xlabel 'Sample'; \
		set ylabel 'Avg Linear Magnitude'; \
		set title 'FFT Average Linear Magnitude'; \
		plot 'out.csv' every ::1 using 1:2 with lines title 'Avg' \
	"

plot_freq: $(TARGET)
	./analyze_wav '$(WAV_FILE)' > out.csv
	awk 'BEGIN { FS = "," } \
		NR == 1 { for (i = 3; i <= NF; i++) { f = $$i + 0; if (f > 0) { freq[i] = f; mc = i } } next } \
		{ if (NR > 2) printf "\n\n"; print "Freq", "Sample\_" $$1+0; for (i = 3; i <= mc; i++) print freq[i], $$i + 0 }' out.csv > out_freq.dat
	gnuplot -p -e "\
		set key autotitle columnheader; \
		set xlabel 'Frequency (Hz)'; \
		set ylabel 'Linear Magnitude'; \
		set title 'FFT Magnitude by Frequency'; \
		plot for [i=0:*] 'out_freq.dat' index i using 1:2 with lines \
	"

clean:
	rm -rf build analyze_wav
