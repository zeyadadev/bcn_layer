CXX := g++
CXXFLAGS := -std=c++17 -fPIC
LDFLAGS := -shared
PREFIX ?= /usr
TARGET_ARCH ?= $(shell dpkg --print-architecture 2>/dev/null || uname -m)

ifeq ($(TARGET_ARCH),aarch64)
ARCH_TAG := aarch64
else ifeq ($(TARGET_ARCH),arm64)
ARCH_TAG := aarch64
else ifeq ($(TARGET_ARCH),armhf)
ARCH_TAG := armhf
else ifeq ($(TARGET_ARCH),armv7l)
ARCH_TAG := armhf
else ifeq ($(TARGET_ARCH),x86_64)
ARCH_TAG := x86_64
else ifeq ($(TARGET_ARCH),amd64)
ARCH_TAG := x86_64
else
ARCH_TAG := x86_64
endif

ifeq ($(ARCH_TAG),aarch64)
INSTALL ?= $(PREFIX)/lib/aarch64-linux-gnu
else ifeq ($(ARCH_TAG),armhf)
INSTALL ?= $(PREFIX)/lib/arm-linux-gnueabihf
else
INSTALL ?= $(PREFIX)/lib/x86_64-linux-gnu
endif

JSON_INSTALL ?= $(PREFIX)/share/vulkan/implicit_layer.d
JSON_TEMPLATE := manifests/libbcn_layer.$(ARCH_TAG).json.in
JSON_NAME := libbcn_layer.$(ARCH_TAG).json
JSON_BUILD := build/$(JSON_NAME)

SOURCES := src/bcn_layer.cpp \
		   src/image.cpp \
	       src/buffer.cpp \
	       src/bcn.cpp \
	       src/command_buffer.cpp \
	       src/queue.cpp \
	       src/fence.cpp \
	       src/logger.cpp

HEADERS := src/bcn_layer.hpp \
		   src/image.hpp \
		   src/buffer.hpp \
		   src/bcn.hpp \
		   src/command_buffer.hpp \
		   src/queue.hpp \
		   src/fence.hpp \
		   src/logger.hpp \
		   src/vk_func.hpp \
		   src/vulkan/vk_layer.h

SPIRV_SHADERS := src/s3tc.spv \
                 src/s3tc_iv.spv \
                 src/rgtc.spv \
                 src/rgtc_iv.spv \
                 src/bc6.spv \
                 src/bc6_iv.spv \
                 src/bc7.spv \
                 src/bc7_iv.spv

SPIRV_HEADERS := src/s3tc_spv.h \
				 src/s3tc_iv_spv.h \
				 src/rgtc_spv.h \
				 src/rgtc_iv_spv.h \
				 src/bc6_spv.h \
				 src/bc6_iv_spv.h \
				 src/bc7_spv.h \
				 src/bc7_iv_spv.h
	      
OUTPUT := libbcn_layer.so

all : $(OUTPUT)

$(JSON_BUILD) : $(JSON_TEMPLATE)
	mkdir -p build
	sed "s|@LIBRARY_PATH@|$(INSTALL)/$(OUTPUT)|g" $< > $@

src/%.spv : src/%.comp
	glslc $< -o $@

src/%_spv.h : src/%.spv
	cd src && xxd -i $(notdir $<) > $(notdir $@)
	
$(OUTPUT) : $(SOURCES) $(SPIRV_HEADERS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $(SOURCES) -o $(OUTPUT)

.PHONY: clean install install-aarch64 install-armhf install-x86_64

install: $(OUTPUT) $(JSON_BUILD)
	install -d $(INSTALL)
	install -m 755 $(OUTPUT) $(INSTALL)/$(OUTPUT)
	install -d $(JSON_INSTALL)
	install -m 644 $(JSON_BUILD) $(JSON_INSTALL)/$(JSON_NAME)

install-aarch64:
	$(MAKE) install TARGET_ARCH=aarch64

install-armhf:
	$(MAKE) install TARGET_ARCH=armhf

install-x86_64:
	$(MAKE) install TARGET_ARCH=x86_64

clean:
	rm -rf $(OUTPUT)
	rm -rf $(SPIRV_SHADERS)
	rm -rf $(SPIRV_HEADERS)
	rm -rf build
