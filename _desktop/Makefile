CC ?= cc
CFLAGS ?= -O2 -g
BUILD_DIR ?= $(CURDIR)/build
SITE ?= ../_site
APP_ID = com.opencodingsociety.Pages
APP_DIR ?= $(HOME)/.local/lib/ocs-pages
DATA_DIR ?= $(if $(XDG_DATA_HOME),$(XDG_DATA_HOME),$(HOME)/.local/share)
PACKAGES = gtk4 webkitgtk-6.0

.PHONY: all install
all: $(BUILD_DIR)/ocs-pages

$(BUILD_DIR)/ocs-pages: main.c Makefile
	pkg-config --exists 'gtk4 >= 4.10' webkitgtk-6.0
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CFLAGS) -Wall -Wextra -Wno-unused-parameter $$(pkg-config --cflags $(PACKAGES)) main.c -o "$@" $$(pkg-config --libs $(PACKAGES))

install: all
	test -s "$(SITE)/index.html"
	test -s "$(SITE)/assets/css/style.css"
	install -d "$(DESTDIR)$(APP_DIR)/site" "$(DESTDIR)$(DATA_DIR)/applications" "$(DESTDIR)$(DATA_DIR)/icons/hicolor/180x180/apps"
	rsync -rt --delete --exclude='.*' "$(SITE)/" "$(DESTDIR)$(APP_DIR)/site/"
	install -m755 "$(BUILD_DIR)/ocs-pages" "$(DESTDIR)$(APP_DIR)/ocs-pages"
	install -m644 ../apple-touch-icon.png "$(DESTDIR)$(DATA_DIR)/icons/hicolor/180x180/apps/$(APP_ID).png"
	sed 's|@APP_DIR@|$(APP_DIR)|g' "$(APP_ID).desktop.in" > "$(DESTDIR)$(DATA_DIR)/applications/$(APP_ID).desktop"

.PHONY: deb
deb:
	sh package-deb.sh "$(SITE)" "$(BUILD_DIR)" "$(or $(VERSION),0.1.0)"

.PHONY: test
test: $(BUILD_DIR)/test-assets
	"$(BUILD_DIR)/test-assets" "$(SITE)"

$(BUILD_DIR)/test-assets: test_assets.c main.c Makefile
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CFLAGS) -Wall -Wextra -Wno-unused-parameter $$(pkg-config --cflags $(PACKAGES)) test_assets.c -o "$@" $$(pkg-config --libs $(PACKAGES))
