// SPDX-License-Identifier: GPL-2.0-or-later
#define TESLA_INIT_IMPL
#include "tesla.hpp"
#include "write.hpp"
#include "panel.hpp"
class DockOverlay : public tsl::Overlay {
public:
    void initServices() override {mountRC=fsOpenSdCardFileSystem(&sd); fsdevMountSdmc();}
    void exitServices() override {finishWrite();if(!mountRC)fsFsClose(&sd); fsdevUnmountDevice("sdmc");}
    std::unique_ptr<tsl::Gui> loadInitialGui() override {return initially<Panel>();}
};
int main(int argc,char **argv){return tsl::loop<DockOverlay>(argc,argv);}
