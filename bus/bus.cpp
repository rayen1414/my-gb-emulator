#include "bus.hpp"
#include "timer/timer.hpp" 
#include "ppu/ppu.hpp"
Bus::Bus() {
    std::fill(std::begin(ram), std::end(ram), 0);
    std::fill(std::begin(rom), std::end(rom), 0);
    std::fill(std::begin(vram), std::end(vram), 0);
    std::fill(std::begin(io),   std::end(io),   0);
    std::fill(std::begin(hram), std::end(hram), 0);
}

Bus::~Bus() {}

uint8_t Bus::readbyte(uint16_t address) {

    if (ppu_ptr && address >= 0xFE00 && address <= 0xFE9F)
    return ppu_ptr->oam[address - 0xFE00];
        // PPU registers 
    if (ppu_ptr) {
        if (address == 0xFF40) return ppu_ptr->lcdc;
        if (address == 0xFF42) return ppu_ptr->scy;
        if (address == 0xFF43) return ppu_ptr->scx;
        if (address == 0xFF44) return ppu_ptr->ly;
        if (address == 0xFF47) return ppu_ptr->bgp;
    }
    if (timer && address >= 0xFF04 && address <= 0xFF07)
        return timer->read(address);

    if (address <= 0x7FFF) return rom[address];
    else if (address >= 0x8000 && address <= 0x9FFF) return vram[address - 0x8000];
    else if (address >= 0xC000 && address <= 0xDFFF) return ram[address - 0xC000];
    else if (address >= 0xE000 && address <= 0xFDFF) return ram[address - 0xE000];
    else if (address >= 0xFF00 && address <= 0xFF7F) return io[address - 0xFF00];
    else if (address >= 0xFF80 && address <= 0xFFFE) return hram[address - 0xFF80];
    else if (address == 0xFFFF) return ie_reg;
    return 0xFF;
}

void Bus::writebyte(uint16_t address, uint8_t value) {
        if (ppu_ptr && address >= 0xFE00 && address <= 0xFE9F) {
            ppu_ptr->oam[address - 0xFE00] = value;
                return;
                }
        if (ppu_ptr) {
        if (address == 0xFF40) { ppu_ptr->lcdc = value; return; }
        if (address == 0xFF42) { ppu_ptr->scy  = value; return; }
        if (address == 0xFF43) { ppu_ptr->scx  = value; return; }
        if (address == 0xFF44) return;   // LY is read-only
        if (address == 0xFF47) { ppu_ptr->bgp  = value; return; }
    }
    if (address == 0xFF01) {
    io[0x01] = value;
    return;
    }   // SB — serial data
    if (address == 0xFF02) {            // SC: transfer control
        io[0x02] = value;
        if (value & 0x80) { //we test if bit 7 is set, which means transfer is requested   
            char c = static_cast<char>(io[0x01]);
            serial_output.push_back(c);         
            std::putchar(c); 
            std::fflush(stdout);      
            io[0x01] = 0xFF;            
            io[0x02] &= ~0x80;  //clear bit 7 to indicate transfer complete        
        }
        return;
    }
    if (timer && address >= 0xFF04 && address <= 0xFF07) {
        timer->write(address, value);
        return;
    }

    if (address <= 0x7FFF) return;
    else if (address >= 0x8000 && address <= 0x9FFF) vram[address - 0x8000] = value;
    else if (address >= 0xC000 && address <= 0xDFFF) ram[address - 0xC000] = value;
    else if (address >= 0xE000 && address <= 0xFDFF) ram[address - 0xE000] = value;
    else if (address >= 0xFF00 && address <= 0xFF7F) io[address - 0xFF00] = value;
    else if (address >= 0xFF80 && address <= 0xFFFE) hram[address - 0xFF80] = value;
    else if (address == 0xFFFF) ie_reg = value;
}

void Bus::read_rom(std::ifstream& rom_file) {
    std::vector<uint8_t> rom_data(
        (std::istreambuf_iterator<char>(rom_file)),
        std::istreambuf_iterator<char>()
    );
    rom_file.close();
    for (size_t i = 0; i < rom_data.size() && i < 32768; i++) {
        rom[i] = rom_data[i];
    }
}
// load some bytes into the ROM to small test
void Bus::load_bytes(const uint8_t* data, size_t len, uint16_t addr) {
    for (size_t i = 0; i < len && (addr + i) <= 0x7FFF; i++)
        rom[addr + i] = data[i];
}