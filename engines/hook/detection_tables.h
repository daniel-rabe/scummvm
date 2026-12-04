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

// HOOK.EXE = RNC-packed MZ executable + EJWLIB resource overlay. The MD5 covers the first 5000
// bytes (the packed executable), which neither the installer nor saving changes.
//  - 1655151: HOOK.1 + HOOK.2 + HOOK.3 as on the disks.
//  - 1655425: an installed copy; the installer appends a 0x112-byte machine fingerprint (copy
//    protection, checked by the original at 091DD, ignored here). The original also writes its
//    saves into the HOOK.SAV entry of the overlay, so an installed EXE differs from install to
//    install after the first 5000 bytes, but not in size.
// One release for five languages: the original picks the text file by the DOS country code.
#define HOOK_ENTRY(size, lang) \
	{ \
		"hook", \
		nullptr, \
		AD_ENTRY1s("HOOK.EXE", "5f24b291ca2a99681dbbfce2963a232e", size), \
		lang, \
		Common::kPlatformDOS, \
		ADGF_UNSTABLE, \
		GUIO4(GUIO_NOSPEECH, GUIO_MIDIADLIB, GUIO_MIDIMT32, GUIO_MIDIGM) \
	}

const ADGameDescription gameDescriptions[] = {
	// DOS, 3 x 720K floppies, as copied from the disks
	HOOK_ENTRY(1655151, Common::EN_ANY),
	HOOK_ENTRY(1655151, Common::FR_FRA),
	HOOK_ENTRY(1655151, Common::DE_DEU),
	HOOK_ENTRY(1655151, Common::ES_ESP),
	HOOK_ENTRY(1655151, Common::IT_ITA),

	// DOS, installed with INSTALL.EXE (install fingerprint appended)
	HOOK_ENTRY(1655425, Common::EN_ANY),
	HOOK_ENTRY(1655425, Common::FR_FRA),
	HOOK_ENTRY(1655425, Common::DE_DEU),
	HOOK_ENTRY(1655425, Common::ES_ESP),
	HOOK_ENTRY(1655425, Common::IT_ITA),

	AD_TABLE_END_MARKER
};

#undef HOOK_ENTRY

} // End of namespace Hook
