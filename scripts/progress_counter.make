SRC_DIR = src
ENGINE_DIR = $(SRC_DIR)/engine
GAME_DIR = $(SRC_DIR)/game
OBJ_DIR = .obj
PRECOMPILED_HEADER_SRC = $(ENGINE_DIR)/config/oglwrap_all.h
CXX_PRECOMPILED_HEADER_EXTENSION = pch
PRECOMPILED_HEADER = $(PRECOMPILED_HEADER_SRC).$(CXX_PRECOMPILED_HEADER_EXTENSION)
PRECOMPILED_HEADER_DEP = $(subst $(SRC_DIR),$(OBJ_DIR),$(PRECOMPILED_HEADER).d)

TP_DIR = thirdparty
FREETYPE_GL_DIR = $(TP_DIR)/freetype-gl
FREETYPE_GL_ARCHIVE = $(FREETYPE_GL_DIR)/libfreetype-gl.a
GLFW_DIR = $(TP_DIR)/glfw
GLFW_ARCHIVE = $(GLFW_DIR)/src/libglfw3.a

ENGINE_CPP_FILES := $(shell find -L $(ENGINE_DIR) -path '$(ENGINE_DIR)/unit_tests' -prune -o -name '*.cpp' -print)
GAME_CPP_FILES := $(shell find -L $(GAME_DIR) -name '*.cpp')
ENGINE_OBJECTS := $(patsubst $(ENGINE_DIR)/%.cpp,$(OBJ_DIR)/engine/%.o,$(ENGINE_CPP_FILES))
GAME_OBJECTS := $(patsubst $(GAME_DIR)/%.cpp,$(OBJ_DIR)/game/%.o,$(GAME_CPP_FILES))
OBJECTS := $(ENGINE_OBJECTS) $(GAME_OBJECTS)
DEPS := $(OBJECTS:.o=.d)

$(shell echo 0 > $(OBJ_DIR)/objs_total)
-include $(DEPS)
-include $(PRECOMPILED_HEADER_DEP)

.PHONY: all

all: $(PRECOMPILED_HEADER) $(OBJECTS) $(FREETYPE_GL_ARCHIVE) $(GLFW_ARCHIVE) progs_counter.make

$(OBJECTS):
	@echo $$((`cat $(OBJ_DIR)/objs_total` + 1)) > $(OBJ_DIR)/objs_total

$(FREETYPE_GL_ARCHIVE):
	@echo $$((`cat $(OBJ_DIR)/objs_total` + 1)) > $(OBJ_DIR)/objs_total

$(GLFW_ARCHIVE):
	@echo $$((`cat $(OBJ_DIR)/objs_total` + 1)) > $(OBJ_DIR)/objs_total

$(PRECOMPILED_HEADER):
	@echo $$((`cat $(OBJ_DIR)/objs_total` + 1)) > $(OBJ_DIR)/objs_total
	@rm -f $(OBJECTS) # have to rebuild every object

%.h:
	@
%.hpp:
	@
%.inl:
	@
%:
	@
