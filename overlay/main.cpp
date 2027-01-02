// SPDX-License-Identifier: GPL-2.0-or-later
#define TESLA_INIT_IMPL
#include "tesla.hpp"
#include "write.hpp"
#include "panel.hpp"
extern "C" void open_view(void);
extern "C" void close_view(void);
class DockOverlay : public tsl::Overlay {
public:
    void initServices() override {open_view();mountRC=fsOpenSdCardFileSystem(&sd); fsdevMountSdmc();}
    void exitServices() override {tsl::hlp::doWithSmSession(close_view);finishWrite();if(!mountRC)fsFsClose(&sd); fsdevUnmountDevice("sdmc");}
    std::unique_ptr<tsl::Gui> loadInitialGui() override {return initially<Panel>();}
};
int main(int argc,char **argv){return tsl::loop<DockOverlay>(argc,argv);}
