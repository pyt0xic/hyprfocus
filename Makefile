SOURCE_FILES=$(wildcard src/*.cpp)

PKG_CFLAGS=`pkg-config --cflags pixman-1 libdrm hyprland pangocairo libinput libudev wayland-server xkbcommon`

all:
	$(CXX) -shared -fPIC --no-gnu-unique $(CXXFLAGS) $(SOURCE_FILES) -o hyprfocus.so -g $(PKG_CFLAGS) -std=c++2b -O2 $(LDFLAGS)
	strip hyprfocus.so

debug:
	$(CXX) -shared -fPIC --no-gnu-unique $(CXXFLAGS) $(SOURCE_FILES) -o hyprfocus.so -g $(PKG_CFLAGS) -std=c++2b -O2 $(LDFLAGS)

clean:
	rm -f ./hyprfocus.so

.PHONY: all debug clean
