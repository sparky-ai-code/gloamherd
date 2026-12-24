CXX = g++
FLAGS = -std=c++20 -O2 -MMD -MP -D_WIN32_WINNT=0x0A00 -Wall -Wextra -Wno-missing-field-initializers -Wno-cast-function-type -Wno-misleading-indentation
LIBS = -static -lopengl32 -lgdi32 -lwinmm -luser32 -lws2_32 -liphlpapi
CORE = gl mesh models2 models3 models4 models5 models6 gear relics house world lands climbs solids ring textures render
GAME = worlds net menu ui hud workshop craft game fights rigs keys sea tide depths boat wilds locks home lings audio main
all: Gloamherd.exe
Gloamherd.exe: $(addprefix build/,$(addsuffix .o,$(CORE) $(GAME) app))
	$(CXX) $^ -o $@ $(LIBS) -mwindows -s
build/%.o: src/%.cpp
	@mkdir -p build
	$(CXX) $(FLAGS) -c $< -o $@
build/app.o: src/app.rc src/icon.ico
	@mkdir -p build
	windres -I src $< -o $@
-include $(wildcard build/*.d)
