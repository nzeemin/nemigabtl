/*  This file is part of NEMIGABTL.
    NEMIGABTL is free software: you can redistribute it and/or modify it under the terms
of the GNU Lesser General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version.
    NEMIGABTL is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
See the GNU Lesser General Public License for more details.
    You should have received a copy of the GNU Lesser General Public License along with
NEMIGABTL. If not, see <http://www.gnu.org/licenses/>. */

// Board.h
//

#pragma once

#include "Defines.h"

class CProcessor;


//////////////////////////////////////////////////////////////////////


// TranslateAddress result code
#define ADDRTYPE_NONE    0
#define ADDRTYPE_RAM     1  // Low RAM
#define ADDRTYPE_HIRAM   2  // High RAM
#define ADDRTYPE_ROM     8  // ROM
#define ADDRTYPE_IO     16  // I/O port
#define ADDRTYPE_TERM   64  // Terminal ports
// Memory 177600-177777 gives HALT
#define ADDRTYPE_DENY  128  // Access denied
#define ADDRTYPE_MASK  255  // RAM type mask

// Trace flags
#define TRACE_NONE         0  // Turn off all tracing
#define TRACE_CPUROM       1  // Trace CPU instructions from ROM
#define TRACE_CPURAM       2  // Trace CPU instructions from RAM
#define TRACE_CPU          3  // Trace CPU instructions (mask)
#define TRACE_CPUINT       7  // Trace CPU interrupts
#define TRACE_TIMER      010  // Trace timer events
#define TRACE_FLOPPY    0100  // Trace floppies
#define TRACE_KEYBOARD 01000  // Trace keyboard events
#define TRACE_ALL    0177777  // Trace all

// Emulator image constants
#define NEMIGAIMAGE_HEADER_SIZE 32
#define NEMIGAIMAGE_SIZE 147456
#define NEMIGAIMAGE_HEADER1 0x494D454E  // "NEMI"
#define NEMIGAIMAGE_HEADER2 0x21214147  // "GA!!"
#define NEMIGAIMAGE_VERSION 0x00010001  // 1.1

//////////////////////////////////////////////////////////////////////

// Sound generator callback function type
typedef void (CALLBACK* SOUNDGENCALLBACK)(unsigned short L, unsigned short R);

// Serial port callback for receiving
// Output:
//   pbyte      Byte received
//   result     true means we have a new byte, false means not ready yet
typedef bool (CALLBACK* SERIALINCALLBACK)(uint8_t* pbyte);

// Serial port callback for translating
// Input:
//   byte       A byte to translate
// Output:
//   result     true means we translated the byte successfully, false means we have an error
typedef bool (CALLBACK* SERIALOUTCALLBACK)(uint8_t byte);

// Parallel port output callback
// Input:
//   byte       An output byte
// Output:
//   result     TRUE means OK, FALSE means we have an error
typedef bool (CALLBACK* PARALLELOUTCALLBACK)(uint8_t byte);

// Instruction callback -- called by CPU right before an instruction is executed
//   address    Address of the instruction, PC value before the fetch
//   opcode     First word of the instruction as fetched
typedef void (CALLBACK* INSTRUCTIONCALLBACK)(const CProcessor* pProc, uint16_t address, uint16_t opcode);

// Interrupt callback -- called by CPU when an interrupt or trap has been taken
//   pProc      Processor that took the interrupt; GetPC()/GetPSW() are the handler address and PSW
//   oldPc      PC where the interrupt appeared
//   vector     Interrupt vector address (HALT interrupts: 0160002 style, as taken)
typedef void (CALLBACK* INTERRUPTCALLBACK)(const CProcessor* pProc, uint16_t oldPc, uint16_t vector);

class CFloppyController;

//////////////////////////////////////////////////////////////////////

class CMotherboard  // NEMIGA computer
{
private:  // Devices
    CProcessor* m_pCPU;  // CPU device
    CFloppyController*  m_pFloppyCtl;  // FDD control
    bool        m_okTimer50OnOff;
private:  // Memory
    uint16_t    m_Configuration;  // See BK_COPT_Xxx flag constants
    uint8_t*    m_pRAM;  // RAM, 8 * 16 = 128 KB
    uint8_t*    m_pROM;  // ROM, 4 KB
public:  // Construct / destruct
    CMotherboard();
    ~CMotherboard();
public:  // Getting devices
    CProcessor* GetCPU() { return m_pCPU; }
public:  // Memory access  //TODO: Make it private
    uint16_t    GetRAMWord(uint16_t offset) const;
    uint16_t    GetHIRAMWord(uint16_t offset) const;
    uint8_t     GetRAMByte(uint16_t offset) const;
    uint8_t     GetHIRAMByte(uint16_t offset) const;
    void        SetRAMWord(uint16_t offset, uint16_t word) const;
    void        SetHIRAMWord(uint16_t offset, uint16_t word);
    void        SetRAMByte(uint16_t offset, uint8_t byte) const;
    void        SetHIRAMByte(uint16_t offset, uint8_t byte);
    uint16_t    GetROMWord(uint16_t offset) const;
    uint8_t     GetROMByte(uint16_t offset) const;
public:  // Debug
    void        DebugTicks();  // One Debug CPU tick -- use for debug step or debug breakpoint
    void        SetCPUBreakpoints(const uint16_t* bps) { m_CPUbps = bps; } // Set CPU breakpoint list
    uint32_t    GetTrace() const { return m_dwTrace; }
    void        SetTrace(uint32_t dwTrace);
    void        SetInstructionCallback(INSTRUCTIONCALLBACK callback);  // nullptr to remove
    void        SetInterruptCallback(INTERRUPTCALLBACK callback);      // nullptr to remove
public:  // System control
    void        SetConfiguration(uint16_t conf);
    uint16_t    GetConfiguration() const { return m_Configuration; }
    void        Reset();  // Reset computer
    void        LoadROM(const uint8_t* pBuffer);  // Load 8 KB ROM image from the buffer
    void        LoadRAM(int startbank, const uint8_t* pBuffer, int length);  // Load data into the RAM
    void        SetTimer50OnOff(bool okOnOff) { m_okTimer50OnOff = okOnOff; }
    bool        IsTimer50OnOff() const { return m_okTimer50OnOff; }
    int         GetSoundChanges() const { return m_SoundChanges; }  // Sound signal 0 to non-0 changes since the beginning of the frame
    void        Tick50();           // Tick 50 Hz - goes to CPU EVNT line
    void        TimerTick();        // Timer Tick, 31250 Hz, 32uS -- dividers are within timer routine
    void        ResetDevices();     // INIT signal
    void        ResetHALT();//DEBUG
public:
    void        ExecuteCPU();  // Execute one CPU instruction
    bool        SystemFrame();  // Do one frame -- use for normal run
    void        KeyboardEvent(uint8_t scancode, bool okPressed);  // Key pressed or released
    //uint16_t        GetPrinterOutPort() const { return m_Port177714out; }
    void        PreProcessHALT();  // Called by the CPU right before the HALT interrupt processing
public:  // Floppy
    bool        AttachFloppyImage(int slot, LPCTSTR sFileName);  // Attach MD image
    bool        AttachFloppyMXImage(int slot, LPCTSTR sFileName);  // Attach MX image
    void        DetachFloppyImage(int slot);
    uint8_t     GetFloppyType(int slot) const;  // See FLOPPY_TYPE_XXX constants
    bool        IsFloppyReadOnly(int slot) const;
    bool        IsFloppyEngineOn() const;    // Check if the floppy drive engine rotates the disks
public:  // Callbacks
    void        SetSoundGenCallback(SOUNDGENCALLBACK callback);
    void        SetSerialCallbacks(SERIALINCALLBACK incallback, SERIALOUTCALLBACK outcallback);
    void        SetParallelOutCallback(PARALLELOUTCALLBACK outcallback);
public:  // Memory
    // Read command for execution
    uint16_t GetWordExec(uint16_t address, bool okHaltMode) { return GetWord(address, okHaltMode, TRUE); }
    // Read word from memory
    uint16_t GetWord(uint16_t address, bool okHaltMode) { return GetWord(address, okHaltMode, FALSE); }
    // Read word
    uint16_t GetWord(uint16_t address, bool okHaltMode, bool okExec);
    // Write word
    void SetWord(uint16_t address, bool okHaltMode, uint16_t word);
    // Read byte
    uint8_t GetByte(uint16_t address, bool okHaltMode);
    // Write byte
    void SetByte(uint16_t address, bool okHaltMode, uint8_t byte);
    // Read word from memory for debugger
    uint16_t GetWordView(uint16_t address, bool okHaltMode, bool okExec, int* pAddrType) const;
    // Read word from port for debugger
    uint16_t GetPortView(uint16_t address) const;
    // Get video buffer address
    const uint8_t* GetVideoBuffer() const;
private:
    // Determine memory type for given address - see ADDRTYPE_Xxx constants
    //   address - the address to use
    //   okHaltMode - processor mode (USER/HALT)
    //   okExec - true: read instruction for execution; false: read memory
    //   pOffset - result - offset in memory plane
    int TranslateAddress(uint16_t address, bool okHaltMode, bool okExec, uint16_t* pOffset) const;
private:  // Access to I/O ports
    uint16_t    GetPortWord(uint16_t address);
    void        SetPortWord(uint16_t address, uint16_t word);
    uint8_t     GetPortByte(uint16_t address);
    void        SetPortByte(uint16_t address, uint8_t byte);
public:  // Saving/loading emulator status
    void        SaveToImage(uint8_t* pImage) const;
    void        LoadFromImage(const uint8_t* pImage);
private:  // Ports: implementation
    void        RegisterHaltRq(uint8_t flags);
    void        WritePort170006Mode(uint8_t mode);  // Запись в младший байт 170006 (РЕЖИМ)
    uint8_t     m_keyscan;          // Скан-код с клавиатуры, ожидающий что его заберут
    bool        m_keypending;       // Флаг того что в m_keyscan ожидает скан-код
    uint8_t     m_Port170006;       // Регистр данных клавиатуры (байт 170006)
    uint8_t     m_Port170007acc;    // Регистр приема HALT-запросов
    uint8_t     m_Port170007;       // Регистр фиксации HALT-запросов (байт 170007)
    uint16_t    m_Port170006wr;     // Регистр 170006 на запись
    bool        m_okHaltHeld;       // Триггер D33.2: ОСТ принят и удерживается, пока в 170006 не запишут D0=0
    bool        m_okHaltReleasePending;  // D0=0 записан, D33.2 сбросится на ближайшей выборке команды (КВЗ)
    uint16_t    m_Port170020;       // Регистр состояния таймера
    uint16_t    m_Port170022;       // Регистр частоты
    uint16_t    m_Port170024;       // Регистр длительности
    uint16_t    m_Port170030;       // Регистр октавы и громкости
    uint16_t    m_Port176500;       // Регистр состояния приёмника последовательного порта (отсутствует на реальной Немиге)
    uint16_t    m_Port176502;       // Регистр данных приёмника последовательного порта (отсутствует на реальной Немиге)
    uint16_t    m_Port176504;       // Регистр состояния передатчика последовательного порта (отсутствует на реальной Немиге)
    uint16_t    m_Port176506;       // Регистр данных передатчика последовательного порта (отсутствует на реальной Немиге)
    uint16_t    m_Port177572;       // Регистр адреса косвенной адресации
    uint16_t    m_Port177574;       // Регистр ??
    uint16_t    m_Port177514;       // Регистр состояния ИРПР
    uint16_t    m_Port177516;       // Регистр данных ИРПР
private:
    const uint16_t* m_CPUbps;  // CPU breakpoint list, ends with 177777 value
    uint32_t    m_dwTrace;  // Trace flags
    uint16_t    m_Timer1div;        // Timer 1 subcounter, based on octave value
    uint16_t    m_Timer1;           // Timer 1 counter, initial value copied from m_Port170022
    uint16_t    m_Timer2;           // Timer 2 counter
    bool        m_okSoundOnOff;
    int         m_SoundPrevValue;   // Previous value of the sound signal
    int         m_SoundChanges;     // Sound signal 0 to non-0 changes since the beginning of the frame
private:
    SOUNDGENCALLBACK m_SoundGenCallback;
    SERIALINCALLBACK    m_SerialInCallback;
    SERIALOUTCALLBACK   m_SerialOutCallback;
    PARALLELOUTCALLBACK m_ParallelOutCallback;

    void        DoSound();
};


//////////////////////////////////////////////////////////////////////
