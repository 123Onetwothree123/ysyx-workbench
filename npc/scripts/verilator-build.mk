ifndef VERILATOR_GENERATED_MK
$(error VERILATOR_GENERATED_MK is not set)
endif
ifndef NPC_CSRC_DIR
$(error NPC_CSRC_DIR is not set)
endif

# 固定 RV32E 配置模块，手写维护，不再由旧配置生成器产出。
NPC_FIXED_CONFIG := $(NPC_CSRC_DIR)/NPCConfig.ixx

NPC_BUILD_WRAPPER := $(abspath $(firstword $(MAKEFILE_LIST)))
NPC_SCRIPTS_DIR := $(dir $(NPC_BUILD_WRAPPER))
NPC_MODULE_SCAN_SCRIPT := $(NPC_SCRIPTS_DIR)gen_module_deps.py

include $(VERILATOR_GENERATED_MK)

ifneq ($(filter clang% icpx%,$(notdir $(CXX))),)
NPC_COMPILER := clang
else
NPC_COMPILER := gcc
endif

STDLIB_LIBCXX ?= n
ifeq ($(NPC_COMPILER)-$(STDLIB_LIBCXX),clang-y)
NPC_STD_MODULE_SRC := /usr/share/libc++/v1/std.cppm
STDLIB_FLAG := -stdlib=libc++
else
NPC_STD_MODULE_SRC := $(lastword $(wildcard /usr/include/c++/*/bits/std.cc))
STDLIB_FLAG :=
endif

STD_MODULE_SRC := $(NPC_STD_MODULE_SRC)

STD_MODULE_OBJ := std_module.o
NPC_PCM_DIR := $(CURDIR)/pcm_cache

NPC_IMPORT_HEADERS := $(shell grep -rhoP '(?<=import <)[^>]+' $(NPC_CSRC_DIR) --include='*.ixx' --include='*.cpp' 2>/dev/null | sort -u)

NPC_MODULE_DEPS_FILE := .npc_module_deps.mk
NPC_SCAN_DEFINES := $(patsubst -D%,%,$(filter -D%,$(strip $(NPC_USER_CXXFLAGS) $(CPPFLAGS))))
NPC_SCAN_DEFINE_ARGS := $(foreach def,$(NPC_SCAN_DEFINES),--define $(firstword $(subst =, ,$(def))))
NPC_SCAN_RESULT := $(shell python3 '$(NPC_MODULE_SCAN_SCRIPT)' --csrc '$(NPC_CSRC_DIR)' --format make --compiler '$(NPC_COMPILER)' $(NPC_SCAN_DEFINE_ARGS) > $(NPC_MODULE_DEPS_FILE))
ifeq ($(.SHELLSTATUS),0)
else
$(error gen_module_deps.py 执行失败: $(NPC_SCAN_RESULT))
endif
include $(NPC_MODULE_DEPS_FILE)

NPC_MODULE_OBJS := $(STD_MODULE_OBJ) $(foreach src,$(NPC_IXX_SRCS),$(if $(filter $(NPC_CSRC_DIR)/%,$(src)),$(subst /,__,$(patsubst $(NPC_CSRC_DIR)/%.ixx,%.ixx.o,$(src))),$(subst /,__,$(notdir $(src))).o))

.PHONY: npc_build_signature_force
npc_build_signature_force:

npc_shell_quote = '$(subst ','"'"',$(1))'

.npc_build_signature: $(NPC_FIXED_CONFIG) npc_build_signature_force
	@set -eu; \
	 tmp=$@.tmp; \
	 cxx_frontend=$$(command -v '$(firstword $(CXX))' 2>/dev/null || printf '%s' unavailable); \
	 cxx_driver=$$(command -v '$(lastword $(CXX))' 2>/dev/null || printf '%s' unavailable); \
	 link_frontend=$$(command -v '$(firstword $(LINK))' 2>/dev/null || printf '%s' unavailable); \
	 link_driver=$$(command -v '$(lastword $(LINK))' 2>/dev/null || printf '%s' unavailable); \
	 { \
	   printf '%s\n' \
	     $(call npc_shell_quote,format=2) \
	     $(call npc_shell_quote,CXX=$(strip $(CXX))) \
	     $(call npc_shell_quote,LINK=$(strip $(LINK))) \
	     $(call npc_shell_quote,OBJCACHE=$(strip $(OBJCACHE))) \
	     $(call npc_shell_quote,CPPFLAGS=$(strip $(CPPFLAGS))) \
	     $(call npc_shell_quote,CXXFLAGS=$(strip $(CXXFLAGS))) \
	     $(call npc_shell_quote,NPC_USER_CXXFLAGS=$(strip $(NPC_USER_CXXFLAGS))) \
	     $(call npc_shell_quote,OPT=$(strip $(OPT))) \
	     $(call npc_shell_quote,OPT_FAST=$(strip $(OPT_FAST))) \
	     $(call npc_shell_quote,OPT_SLOW=$(strip $(OPT_SLOW))) \
	     $(call npc_shell_quote,CFG_CXXFLAGS_STD=$(strip $(CFG_CXXFLAGS_STD))) \
	     $(call npc_shell_quote,NPC_COMPILER=$(strip $(NPC_COMPILER))) \
	     $(call npc_shell_quote,NPC_STD_MODULE_SRC=$(strip $(NPC_STD_MODULE_SRC))) \
	     $(call npc_shell_quote,STDLIB_FLAG=$(strip $(STDLIB_FLAG))) \
	     $(call npc_shell_quote,NPC_MODULE_DEP_FLAGS=$(strip $(NPC_MODULE_DEP_FLAGS))) \
	     $(call npc_shell_quote,STDLIB_LIBCXX=$(strip $(STDLIB_LIBCXX))) \
	     $(call npc_shell_quote,VM_USER_CFLAGS=$(strip $(VM_USER_CFLAGS))) \
	     $(call npc_shell_quote,LDFLAGS=$(strip $(LDFLAGS))) \
	     $(call npc_shell_quote,LOADLIBES=$(strip $(LOADLIBES))) \
	     $(call npc_shell_quote,LDLIBS=$(strip $(LDLIBS))) \
	     $(call npc_shell_quote,LIBS=$(strip $(LIBS))) \
	     $(call npc_shell_quote,SC_LIBS=$(strip $(SC_LIBS))) \
	     $(call npc_shell_quote,VM_USER_LDFLAGS=$(strip $(VM_USER_LDFLAGS))) \
	     $(call npc_shell_quote,VM_USER_LDLIBS=$(strip $(VM_USER_LDLIBS))); \
	   printf 'CXX_FRONTEND=%s\nCXX_DRIVER=%s\n' "$$cxx_frontend" "$$cxx_driver"; \
	   printf '%s\n' 'CXX_VERSION_BEGIN'; \
	   $(CXX) --version 2>&1; \
	   printf '%s\n' 'CXX_VERSION_END'; \
	   printf 'LINK_FRONTEND=%s\nLINK_DRIVER=%s\n' "$$link_frontend" "$$link_driver"; \
	   printf '%s\n' 'LINK_VERSION_BEGIN'; \
	   $(LINK) --version 2>&1; \
	   printf '%s\n' 'LINK_VERSION_END'; \
	   printf 'WRAPPER_SHA256='; sha256sum '$(NPC_BUILD_WRAPPER)' | cut -d' ' -f1; \
	   printf 'NPC_MODULE_SHA256='; sha256sum '$(NPC_FIXED_CONFIG)' | cut -d' ' -f1; \
	 } > "$$tmp"; \
	 if test -f $@ && cmp -s "$$tmp" $@; then \
	   rm -f "$$tmp"; \
	 else \
	   mv -f "$$tmp" $@; \
	 fi

.npc_top_header_signature: $(VM_PREFIX).h
	@new_sig=$$(sha256sum $< | cut -d' ' -f1); \
	 old_sig=$$(test -f $@ && sed -n '1p' $@ || true); \
	 if test "$$new_sig" != "$$old_sig"; then printf '%s\n' "$$new_sig" > $@; fi

ifeq ($(NPC_COMPILER),gcc)

NPC_MODULE_DEP_FLAGS := -Mno-modules

ifneq ($(strip $(CXX_IMPORTS)),)
.PHONY: $(CXX_IMPORTS)
$(CXX_IMPORTS):
endif

NPC_HEADER_GCM := $(foreach h,$(NPC_IMPORT_HEADERS),gcm.cache/$(h).gcm)
$(NPC_HEADER_GCM): gcm.cache/%.gcm: .npc_build_signature
	@mkdir -p gcm.cache
	@echo "  CXX HEADER <$*>"
	$(CXX) $(CPPFLAGS) $(NPC_USER_CXXFLAGS) $(NPC_MODULE_DEP_FLAGS) -x c++-system-header $*

npc_module_obj = $(if $(filter $(NPC_CSRC_DIR)/%,$(1)),$(subst /,__,$(patsubst $(NPC_CSRC_DIR)/%.ixx,%.ixx.o,$(1))),$(subst /,__,$(notdir $(1))).o)
NPC_MODULE_OBJS_IXX := $(foreach src,$(NPC_IXX_SRCS),$(call npc_module_obj,$(src)))

$(STD_MODULE_OBJ): $(STD_MODULE_SRC) .npc_build_signature
	@mkdir -p gcm.cache
	@echo "  CXX MODULE std"
	$(CXX) $(CPPFLAGS) $(NPC_USER_CXXFLAGS) $(NPC_MODULE_DEP_FLAGS) -x c++ -c $< -o $@

define NPC_GCC_MODULE_RULE
$(call npc_module_obj,$(1)): $(1) $(NPC_FIXED_CONFIG) .npc_build_signature .npc_top_header_signature $(NPC_HEADER_GCM)
	@echo "  CXX MODULE $(notdir $(1))"
	$(CXX) $(CPPFLAGS) $(NPC_USER_CXXFLAGS) $(NPC_MODULE_DEP_FLAGS) -x c++ -c $(1) -o $(call npc_module_obj,$(1))
endef
$(foreach src,$(NPC_IXX_SRCS),$(eval $(call NPC_GCC_MODULE_RULE,$(src))))

.npc_modules_built: $(STD_MODULE_OBJ) $(NPC_MODULE_OBJS_IXX) $(NPC_HEADER_GCM) $(NPC_IXX_SRCS) $(NPC_FIXED_CONFIG) $(STD_MODULE_SRC) .npc_top_header_signature .npc_build_signature
	@mkdir -p gcm.cache
	@touch $@

$(VK_USER_OBJS): .npc_modules_built
$(VK_USER_OBJS): private CPPFLAGS += $(NPC_USER_CXXFLAGS) $(NPC_MODULE_DEP_FLAGS)

endif

ifeq ($(NPC_COMPILER),clang)

NPC_STD_FLAG := $(lastword $(filter -std=%,$(CPPFLAGS) $(NPC_USER_CXXFLAGS)))
NPC_CLANG_MODULE_FLAGS := -fprebuilt-module-path=$(NPC_PCM_DIR) -Wno-reserved-module-identifier

$(NPC_PCM_DIR)/std.pcm: $(STD_MODULE_SRC) .npc_build_signature
	@mkdir -p $(NPC_PCM_DIR)
	$(CXX) $(CPPFLAGS) $(NPC_STD_FLAG) $(STDLIB_FLAG) -x c++-module --precompile $< -o $@

$(STD_MODULE_OBJ): $(NPC_PCM_DIR)/std.pcm
	@$(CXX) $(NPC_STD_FLAG) $(STDLIB_FLAG) -c $< -o $@

NPC_HEADER_PCM := $(foreach h,$(NPC_IMPORT_HEADERS),$(NPC_PCM_DIR)/$(subst /,_,$(h)).pcm)
$(NPC_HEADER_PCM): $(NPC_PCM_DIR)/%.pcm: .npc_build_signature
	@mkdir -p $(NPC_PCM_DIR)
	@echo "  CXX HEADER <$(subst _,/,$*)>"
	$(CXX) $(NPC_STD_FLAG) -x c++-system-header $(subst _,/,$*) --precompile -o $@

npc_module_obj = $(if $(filter $(NPC_CSRC_DIR)/%,$(1)),$(subst /,__,$(patsubst $(NPC_CSRC_DIR)/%.ixx,%.ixx.o,$(1))),$(subst /,__,$(notdir $(1))).o)
# clang 的 -fprebuilt-module-path 按模块名查找 <module-name>.pcm，
# 不能沿用源文件路径。分区模块 m:part 的 PCM 文件名是 m-part.pcm。
npc_module_name = $(shell sed -n 's/^\(export \)\?module \([^;][^;]*\);.*/\2/p' $(1) | head -n1 | tr -d '[:space:]')
npc_module_pcm = $(NPC_PCM_DIR)/$(subst :,-,$(call npc_module_name,$(1))).pcm
NPC_MODULE_OBJS_IXX := $(foreach src,$(NPC_IXX_SRCS),$(call npc_module_obj,$(src)))
NPC_MODULE_PCMS := $(foreach src,$(NPC_IXX_SRCS),$(call npc_module_pcm,$(src)))

define NPC_CLANG_MODULE_RULE
$(call npc_module_pcm,$(1)): $(1) .npc_build_signature
	@mkdir -p $(NPC_PCM_DIR)
	@echo "  CXX MODULE $(notdir $(1))"
	$(CXX) $(CPPFLAGS) $(NPC_STD_FLAG) $(NPC_CLANG_MODULE_FLAGS) -x c++-module --precompile $(1) -o $(call npc_module_pcm,$(1))

$(call npc_module_obj,$(1)): $(call npc_module_pcm,$(1))
	@echo "  CXX MODULE OBJECT $(notdir $(1))"
	$(CXX) $(NPC_STD_FLAG) -c $(NPC_CLANG_MODULE_FLAGS) $(call npc_module_pcm,$(1)) -o $(call npc_module_obj,$(1))
endef
$(foreach src,$(NPC_IXX_SRCS),$(eval $(call NPC_CLANG_MODULE_RULE,$(src))))

.npc_modules_built: $(STD_MODULE_OBJ) $(NPC_MODULE_PCMS) $(NPC_MODULE_OBJS_IXX) $(NPC_HEADER_PCM) $(NPC_IXX_SRCS) .npc_top_header_signature .npc_build_signature
	@touch $@

$(VK_USER_OBJS): .npc_modules_built
$(VK_USER_OBJS): private CPPFLAGS += $(NPC_STD_FLAG) $(NPC_CLANG_MODULE_FLAGS)

endif

LDFLAGS += $(NPC_MODULE_OBJS)
