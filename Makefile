
GCC := g++

# gnu++23 allows system headers to cooperate with c++23 modules
CFLAGS := -std=gnu++23 -Iinclude

# posix definitions that glibc expects before wxWidgets
CFLAGS += -D_GNU_SOURCE
CFLAGS += -O2 -Wall -Wextra -Wno-cast-function-type
# wxWidgets in global module fragment disturbs wx/color.h
CFLAGS += -Wno-expose-global-module-tu-local
# wxWidgets in global module fragment or new 3.3 version don't recognise WXUNUSED makro
CFLAGS += -Wno-unused-parameter

# gcc specific
MFLAGS := -fmodules-ts
#-fmodule-mapper=gcm.cache/local.gcm

WX_PORT       ?= $(shell wx-config --query-toolkit)
WX_VERSION    ?= $(shell wx-config --query-version)

WX_CONF_FLAGS := '--unicode=yes --static=no'
WX_CONF_FLAGS += '--toolkit='$(WX_PORT)
WX_CONF_FLAGS += '--version='$(WX_VERSION)

# so glibc don't split under c++23 (again)
WX_DEFS       := -D_GNU_SOURCE

# ensure after base flags
WX_CFLAGS     := $(shell wx-config --cxxflags $(WX_CONF_FLAGS)) $(WX_DEFS)
WX_LIBS       := $(shell wx-config $(WX_CONF_FLAGS) --libs core,base,gl) 

src_dir := src
obj_dir := obj
cmis_dir := gcm.cache

MDIRS := src/ $(addprefix src/, model view control tests)

vpath %.cppm $(MDIRS)
vpath %.cpp $(MDIRS)
vpath %.h $(MDIRS)
vpath %.o $(obj_dir)
vpath %.gcm $(cmis_dir)

std:
	$(GCC) $(CFLAGS) $(MFLAGS) --compile-std-module -fmodule-only

# # # MODEL # # #
#               #
# # # # # # # # #
msrcs := types.cppm statics_model.cppm sets.cppm functions.cppm context.cppm model.cppm
mobjs := $(patsubst %.cppm, %.o, $(msrcs))

$(mobjs): %.o: %.cppm | $(obj_dir)
	$(GCC) $(CFLAGS) $(MFLAGS) -c $< -o $(obj_dir)/$@ 

model:	$(mobjs)

# # # CONTROL # # #
#                 #
# # # # # # # # # #
csrcs := runtime.cppm computing.cppm to_string.cppm control.cppm
cobjs := $(patsubst %.cppm, %.o, $(csrcs))

$(cobjs): %.o: %.cppm | $(obj_dir)
	$(GCC) $(CFLAGS) $(MFLAGS) -c $< -o $(obj_dir)/$@ 

control: model $(cobjs)

# # # VIEW  # # # #
#                 #
# # # # # # # # # # vsrcs := viewtypes.cppm widgets.cppm frame.cppm gl.cppm view.cppm
vsrcs := viewtypes.cppm wxwrapper.cppm widgets.cppm frame.cppm gl.cppm view.cppm
vobjs := $(patsubst %.cppm, %.o, $(vsrcs))

$(vobjs): %.o: %.cppm | $(obj_dir)
	$(GCC) $(CFLAGS) $(MFLAGS) $(WX_CFLAGS) -c $< -o $(obj_dir)/$@ 

view:	$(vobjs)

# # # MAIN  # # # #
#                 #
# # # # # # # # # #
mainsrc := main.cpp glad.cpp
mainobj := $(patsubst %.cpp, %.o, $(mainsrc))

$(mainobj): %.o: %.cpp | $(obj_dir)
	$(GCC) $(CFLAGS) $(MFLAGS) $(WX_CFLAGS) -c $< -o $(obj_dir)/$@

modules: model control view

main:	modules $(mainobj)

objs := $(mobjs) $(cobjs) $(vobjs) $(mainobj)

TARGET := CPLXMap
link:   $(TARGET)

$(TARGET): $(objs)
	$(MAKE) modules
	$(GCC) $(CFLAGS) $(addprefix $(obj_dir)/, $(notdir $^)) $(WX_LIBS) -lGL -ldl -o $@

all:    std $(TARGET)

# # # TESTS # # # #
# Have to have to_string and it got to reside in control module
# due to c++23 module's interface/implementation limitations.
#  
tmobjs := $(mobjs) $(cobjs) test.model.o
tcobjs := $(mobjs) $(cobjs) test.control.o
tvobjs := $(mobjs) $(cobjs) $(vobjs) test.view.o

test.model.o: test.model.cpp | $(obj_dir)
	$(GCC) $(CFLAGS) $(MFLAGS) -c $< -o $(obj_dir)/$@
test.model: $(tmobjs)
	$(GCC) $(CFLAGS) $(addprefix $(obj_dir)/, $(notdir $^)) -o $@
test.control.o: test.control.cpp | $(obj_dir)
	$(GCC) $(CFLAGS) $(MFLAGS) -c $< -o $(obj_dir)/$@
test.control: $(tcobjs)
	$(GCC) $(CFLAGS) $(addprefix $(obj_dir)/, $(notdir $^)) -o $@
test.view.o: test.view.cpp | $(obj_dir)
	$(GCC) $(CFLAGS) $(MFLAGS) $(WX_FLAGS) -c $< -o $(obj_dir)/$@
test.view: $(tvobjs)

$(obj_dir):
	mkdir -p $(obj_dir)

clean-model:
	rm -f obj/types.o obj/sets.o obj/functions.o obj/context.o obj/model.o

clean-control:
	rm -f obj/to_string.o obj/runtime.o obj/computing.o obj/control.o

clean-view:
	rm -f obj/viewtypes.o obj/widgets.o obj/gl.o obj/frame.o obj/view.o

clean:
	rm -rf $(obj_dir)/*.o CPLXMap
	rm -rf $(cmis_dir)/model* $(cmis_dir)/view* $(cmis_dir)/control*	
	rm -rf test.*

clean-all:
	rm -rf obj
	rm -rf gcm.cache
	rm -f CPLXMap
	rm -f test.*

backup_dir := /workspace/tgz_cplxmap
try-backup:
	@find . -name '*~' 
	@find . -name '.#*' 
	@find . -name '*#' 
	@echo $(backup_dir)/project_fullview_$(shell date +'%Y%m%d%H%M').tgz

backup:
	find . -name '*~' -delete
	find . -name '.#*' -delete
	find . -name '*#' -delete
	tar -zcvf $(backup_dir)/project_fullview_$(shell date +'%Y%m%d%H%M').tgz ../project_fullview ../last
vars:
	@echo "Objects:        " $(objs)	
	@echo "Compile flags:  " $(CFLAGS)
	@echo "Module flags:   " $(MFLAGS)
	@echo "wxWidget flags: " $(WX_CFLAGS)
	@echo "wxWidget libs:  " $(WX_LIBS)

.PHONY:	std model view control modules main link 
.PHONY:	test.model test.control test.view
.PHONY: all clean clean-all try-backup backup vars

