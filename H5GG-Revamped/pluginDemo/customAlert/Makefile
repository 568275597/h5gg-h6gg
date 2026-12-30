ARCHS = arm64
TARGET = iphone:15.6:11.4

THEOS_PLATFORM_DEB_COMPRESSION_TYPE = gzip

include $(THEOS)/makefiles/common.mk

LIBRARY_NAME = customAlert

customAlert_FILES = Tweak.mm
customAlert_FRAMEWORKS = UIKit JavaScriptCore
customAlert_CFLAGS = -fobjc-arc -fvisibility=hidden
customAlert_CCFLAGS = -fobjc-arc -fvisibility=hidden -std=c++11
customAlert_INSTALL_PATH = /usr/local/lib
customAlert_INSTALL = 0

include $(THEOS_MAKE_PATH)/library.mk
