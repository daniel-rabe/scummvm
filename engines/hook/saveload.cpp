/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/savefile.h"
#include "common/stream.h"
#include "common/translation.h"

#include "engines/metaengine.h"

#include "hook/hook.h"

namespace Hook {

/*
 * A save is what HOOK.SAV holds per slot (docs/formats.md "Save games"): the data segment
 * DS:86A7..A91E, in_use first and the 16-bit byte sum of the rest last. Nothing else is
 * saved; a load enters the saved room at its saved entry, as the original does.
 *
 * ScummVM file: "HOOK" u32, u8 version, u16 size, the slot bytes, then the extended header.
 * The panel's slots 1..5 are ScummVM slots 1..5.
 */

static const uint32 kSaveMagic = MKTAG('H', 'O', 'O', 'K');
static const byte kSaveVersion = 1;
static const uint16 kDsSave = 0x86A7;
static const uint16 kSaveSize = 0x2278;
static const uint16 kDsOptions = 0xCE9B;
static const uint16 kDsVerbButtons = 0x0D40;
static const uint16 kVerbLatched = 0x8000;
static const uint16 kDsPanelName = 0x0504;		// "panel.bin"
static const uint16 kDsPanel2Name = 0x050E;		// "panel2.bin"

static uint16 checksum(const byte *p) {
	uint16 sum = 0;
	for (uint i = 0; i < kSaveSize - 2u; i++)
		sum += p[i];
	return sum;
}

bool HookEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	return _inGame;
}

bool HookEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	// The original saves from its panel only (Peter standing, no scene running), and not from
	// room 39 on, where the panel is gone
	return _inGame && _room.number() < 0x27 && _modal == kModalNone && !sequenceRunning() &&
		   !_convActive && _speechTotal == 0 && _roomCountdown <= 0 && !_pickupTimer && !_giveTimer;
}

const byte *HookEngine::saveSlotData() {
	// ported: C678. Peter, the view and the walk node go in (none of it is read back)
	setDsWord(0x86A9, _player.actor.x);
	setDsWord(0x86AB, _player.actor.y);
	setDsWord(0x86AD, _scrollX);
	setDsWord(0x86AF, _scrollY);
	setDsWord(0x86B1, _player.facing);
	setDsWord(0x86A7, 1);
	setDsWord(kDsSave + kSaveSize - 2, checksum(dsPtr(kDsSave)));
	return dsPtr(kDsSave);
}

Common::Error HookEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	const byte *data = saveSlotData();
	stream->writeUint32BE(kSaveMagic);
	stream->writeByte(kSaveVersion);
	stream->writeUint16LE(kSaveSize);
	stream->write(data, kSaveSize);
	return stream->err() ? Common::kWritingFailed : Common::kNoError;
}

Common::Error HookEngine::loadGameStream(Common::SeekableReadStream *stream) {
	if (stream->readUint32BE() != kSaveMagic || stream->readByte() > kSaveVersion ||
		stream->readUint16LE() != kSaveSize)
		return Common::kUnknownError;
	byte data[kSaveSize];
	if (stream->read(data, kSaveSize) != kSaveSize)
		return Common::kReadingFailed;
	return loadSlotData(data);
}

Common::Error HookEngine::loadSlotData(const byte *data) {
	// ported: C524
	if (READ_LE_UINT16(data + kSaveSize - 2) != checksum(data) || !READ_LE_UINT16(data))
		return Common::kReadingFailed;
	memcpy(_ds.data() + kDsSave, data, kSaveSize);

	// Peter's sprite file and the panel; then the room as on a room change (0C8B2)
	loadPeterBank(dsWord(0x86EF));
	loadPanel((const char *)dsPtr(dsWord(0x86F7) >= 0x27 ? kDsPanel2Name : kDsPanelName));
	resetTransient();
	_inGame = true;
	if (!enterRoom(dsWord(0x86F7), dsWord(0x86F9)))
		return Common::kReadingFailed;
	return Common::kNoError;
}

void HookEngine::importOriginalSaves() {
	// The original keeps its saves inside HOOK.EXE: its file opener (002DA) only searches the
	// EJWLIB overlay of the EXE, which it opens read/write, and load/save (0C524, 0C678) read and
	// write the slots of the overlay entry HOOK.SAV in place. (0C802 would create a loose
	// hook.sav, but the start-up call to it is skipped.) The entry is "HOOK LOAD/SAVE DATA", then
	// 5 slots of the same bytes as ours. A loose HOOK.SAV in the game folder (e.g. one extracted
	// by hand) is read instead if present. Used slots go to the same ScummVM slots, once per
	// target, and never over an existing save. The entry shipped on the disks has 5 empty slots.
	// (The key was "original_saves_imported" when only a loose HOOK.SAV was read; it is new so
	// targets started before still import the saves from the EXE once.)
	static const char *const kImportedKey = "exe_saves_imported";
	if (ConfMan.getBool(kImportedKey))
		return;
	Buffer sav;
	Common::File f;
	if (f.open("HOOK.SAV")) {
		sav.resize(f.size());
		if (f.read(sav.data(), sav.size()) != sav.size())
			sav.clear();
	} else if (!_res.load("HOOK.SAV", sav)) {
		sav.clear();
	}
	static const uint kHeaderSize = 19;
	if (sav.size() < kHeaderSize || memcmp(sav.data(), "HOOK LOAD/SAVE DATA", kHeaderSize))
		return;
	for (int slot = 1; slot <= 5; slot++) {
		uint32 pos = kHeaderSize + (slot - 1) * kSaveSize;
		if (pos + kSaveSize > sav.size())
			break;
		const byte *data = sav.data() + pos;
		if (!READ_LE_UINT16(data) || READ_LE_UINT16(data + kSaveSize - 2) != checksum(data))
			continue;
		Common::String name = getSaveStateName(slot);
		if (_saveFileMan->exists(name)) {
			warning("Hook: HOOK.SAV slot %d not imported, ScummVM slot %d is in use", slot, slot);
			continue;
		}
		Common::OutSaveFile *out = _saveFileMan->openForSaving(name);
		if (!out)
			continue;
		out->writeUint32BE(kSaveMagic);
		out->writeByte(kSaveVersion);
		out->writeUint16LE(kSaveSize);
		out->write(data, kSaveSize);
		// play time: the 32-bit tick counter [86FD]
		uint32 ticks = READ_LE_UINT32(data + 0x86FD - kDsSave);
		getMetaEngine()->appendExtendedSave(out, (uint32)((uint64)ticks * kRetracesPerTick * 1000 / kRetraceHz),
											Common::String::format("HOOK.SAV slot %d", slot), false);
		out->finalize();
		delete out;
		debugC(1, kDebugScript, "imported HOOK.SAV slot %d", slot);
	}
	ConfMan.setBool(kImportedKey, true);
	ConfMan.flushToDisk();
}

void HookEngine::optionsTick() {
	// ported: C398. USE on the save disk (08C18) requests the panel ([CE9B] = 1); it comes up
	// once Peter stands and the view is not scrolling. Slots 1..5 are the verb buttons.
	uint16 state = dsWord(kDsOptions);
	if (!state)
		return;
	if (_room.number() >= 0x27) {
		setDsWord(kDsOptions, 0);
		return;
	}
	if (state == 1) {
		if (_player.isWalking() || _scrollRequest[0] || _scrollRequest[1] || _scrollRequest[2] || _scrollRequest[3])
			return;
		_optionsReturn = _panelName;
		loadPanel("PANEL3.BIN");
		setDsWord(kDsOptions, 3);
		return;
	}
	if (!_clickLeft)
		return;
	_clickLeft = false;
	playEffect(0);	// C464
	if (_mouse.y < kViewHeight) {
		closeOptions();	// C47A: a click in the view
		return;
	}
	int x = _mouse.x, y = _mouse.y - kViewHeight;
	// 073DE: a number button latches like a verb
	for (uint i = 0; i < 5; i++) {
		uint16 b = kDsVerbButtons + 12 * i;
		if (x >= (int16)dsWord(b) && y >= (int16)dsWord(b + 2) && x < (int16)dsWord(b + 4) && y < (int16)dsWord(b + 6)) {
			uint16 v = kVerbLatched | (i + 1);
			_verb = (_verb == v) ? 0 : v;
			return;
		}
	}
	int slot = _verb & 0xF;
	if (y < 0x32 || y >= 0x3E || !slot)
		return;
	if (x >= 0x69 && x < 0x94) {
		// C524: an empty or bad slot leaves the panel up
		debugC(1, kDebugScript, "load slot %d", slot);
		loadGameState(slot);
	} else if (x >= 0xB2 && x < 0xDC) {
		// C678
		debugC(1, kDebugScript, "save slot %d", slot);
		if (saveGameState(slot, Common::String::format("Slot %d", slot)).getCode() == Common::kNoError)
			closeOptions();
	}
}

void HookEngine::closeOptions() {
	// C487 / C6EE: the normal panel back, no verb, no selected item
	loadPanel(_optionsReturn.empty() ? "PANEL.BIN" : _optionsReturn.c_str());
	_verb = _prevVerb = 0;
	_itemSelected = false;
	_itemX = 0;
	setDsWord(0xABC9, 0);
	setDsWord(kDsOptions, 0);
}

} // End of namespace Hook
