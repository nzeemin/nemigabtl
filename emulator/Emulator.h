/*  This file is part of NEMIGABTL.
    NEMIGABTL is free software: you can redistribute it and/or modify it under the terms
of the GNU Lesser General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version.
    NEMIGABTL is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
See the GNU Lesser General Public License for more details.
    You should have received a copy of the GNU Lesser General Public License along with
NEMIGABTL. If not, see <http://www.gnu.org/licenses/>. */

// Emulator.h

#pragma once

#include "emubase/Board.h"

//////////////////////////////////////////////////////////////////////


enum EmulatorConfiguration
{
    EMU_CONF_NEMIGA303 = 303,
    EMU_CONF_NEMIGA405 = 405,
    EMU_CONF_NEMIGA406 = 406,
};


//////////////////////////////////////////////////////////////////////

const int MAX_BREAKPOINTCOUNT = 16;
const int MAX_WATCHPOINTCOUNT = 16;

extern CMotherboard* g_pBoard;
extern int g_nEmulatorConfiguration;  // Current configuration
extern bool g_okEmulatorRunning;

extern uint8_t* g_pEmulatorRam;  // RAM values - for change tracking
extern uint8_t* g_pEmulatorChangedRam;  // RAM change flags
extern uint16_t g_wEmulatorCpuPC;      // Current PC value
extern uint16_t g_wEmulatorPrevCpuPC;  // Previous PC value


//////////////////////////////////////////////////////////////////////


bool Emulator_Init();
bool Emulator_InitConfiguration(uint16_t configuration);
LPCTSTR Emulator_GetConfigurationName();
void Emulator_Done();

bool Emulator_AddCPUBreakpoint(uint16_t address);
bool Emulator_RemoveCPUBreakpoint(uint16_t address);
void Emulator_SetTempCPUBreakpoint(uint16_t address);
const uint16_t* Emulator_GetCPUBreakpointList();
bool Emulator_IsBreakpoint();
bool Emulator_IsBreakpoint(uint16_t address);
void Emulator_RemoveAllBreakpoints();

bool Emulator_AddWatchpoint(uint16_t address);
const uint16_t* Emulator_GetWatchpointList();
bool Emulator_RemoveWatchpoint(uint16_t address);
void Emulator_RemoveAllWatchpoints();

void Emulator_SetSound(bool soundOnOff);
bool Emulator_SetSerial(bool serialOnOff, LPCTSTR serialPort);
void Emulator_SetParallel(bool parallelOnOff);
void Emulator_Start();
void Emulator_Stop();
void Emulator_Reset();
bool Emulator_SystemFrame();
void Emulator_SetSpeed(uint16_t realspeed);

void Emulator_GetScreenSize(int scrmode, int* pwid, int* phei);
const uint32_t * Emulator_GetPalette();
void Emulator_PrepareScreenRGB32(void* pBits, int screenMode);

// Instruction history, always recorded
const int INSTR_HISTORY_SIZE = 256;  // Must be a power of two

// A record is either an executed instruction or an interrupt taken by the processor
struct InstructionRecord
{
    uint16_t pc;        // Instruction: its address; interrupt: PC where the interrupt appeared
    uint16_t words[3];  // Instruction: opcode and two next words, the instruction is at most 3 words long;
    // interrupt: vector, new PC, new PSW
    uint16_t psw;       // Instruction: PSW before it; interrupt: new PSW
    bool     interrupt; // true = interrupt record
};

int Emulator_GetHistoryLength();
const InstructionRecord& Emulator_GetHistoryRecord(int index);  // index 0 = most recent
void Emulator_ClearHistory();
LPCTSTR Emulator_GetInterruptName(uint16_t vector);  // Short name of the interrupt vector

#if !defined(PRODUCT)
// Set trace flags (TRACE_xxx); the instruction callback itself is always installed
void Emulator_SetTrace(uint32_t dwTrace);
#endif

// Update cached values after Run or Step
void Emulator_OnUpdate();
uint16_t Emulator_GetChangeRamStatus(int addrtype, uint16_t address);

bool Emulator_SaveImage(LPCTSTR sFilePath);
bool Emulator_LoadImage(LPCTSTR sFilePath);


//////////////////////////////////////////////////////////////////////
