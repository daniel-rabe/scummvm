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

namespace Hook {

const PlainGameDescriptor hookGames[] = {
	{ "hook", "Hook" },
	{ nullptr, nullptr }
};

const ADGameDescription gameDescriptions[] = {
	// DOS, 3 x 720K floppies. HOOK.EXE = RNC-packed MZ executable + EJWLIB resource overlay.
	// One release for five languages: the original picks the text file by the DOS country code.
	// No file size: the installer appends a 0x112-byte copy-protection block (1655151 bytes
	// as on the disks, 1655425 installed; checked by the original at 091DD, ignored here) and
	// the original writes its saves into the HOOK.SAV entry of the overlay; the MD5 of the
	// first 5000 bytes is the same for all of them.
	{
		"hook",
		nullptr,
		AD_ENTRY1s("HOOK.EXE", "5f24b291ca2a99681dbbfce2963a232e", AD_NO_SIZE),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO4(GUIO_NOSPEECH, GUIO_MIDIADLIB, GUIO_MIDIMT32, GUIO_MIDIGM)
	},
	{
		"hook",
		nullptr,
		AD_ENTRY1s("HOOK.EXE", "5f24b291ca2a99681dbbfce2963a232e", AD_NO_SIZE),
		Common::FR_FRA,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO4(GUIO_NOSPEECH, GUIO_MIDIADLIB, GUIO_MIDIMT32, GUIO_MIDIGM)
	},
	{
		"hook",
		nullptr,
		AD_ENTRY1s("HOOK.EXE", "5f24b291ca2a99681dbbfce2963a232e", AD_NO_SIZE),
		Common::DE_DEU,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO4(GUIO_NOSPEECH, GUIO_MIDIADLIB, GUIO_MIDIMT32, GUIO_MIDIGM)
	},
	{
		"hook",
		nullptr,
		AD_ENTRY1s("HOOK.EXE", "5f24b291ca2a99681dbbfce2963a232e", AD_NO_SIZE),
		Common::ES_ESP,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO4(GUIO_NOSPEECH, GUIO_MIDIADLIB, GUIO_MIDIMT32, GUIO_MIDIGM)
	},
	{
		"hook",
		nullptr,
		AD_ENTRY1s("HOOK.EXE", "5f24b291ca2a99681dbbfce2963a232e", AD_NO_SIZE),
		Common::IT_ITA,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO4(GUIO_NOSPEECH, GUIO_MIDIADLIB, GUIO_MIDIMT32, GUIO_MIDIGM)
	},

	AD_TABLE_END_MARKER
};

} // End of namespace Hook
