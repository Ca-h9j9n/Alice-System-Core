/*
	ALICE SOFT SYSTEM1 for Win32

	D.P.S. - Dream Program System
	Intruder -桜屋敷の探索-
	Little Vampire
	あぶないてんぐ伝説
	クレセントムーンがぁる
	婦警さん物語ＶＸ

	[ NACT - command ]
*/

#include "nact.h"
#include "cg.h"
#include "toushin_intro.h"
#include "toushin_map.h"
#include <algorithm>
#include <map>
#include "ags.h"
#include "mako.h"
#include "msgskip.h"
#include "game_id.h"
#include "fileio.h"
#include "encoding.h"
#include "texthook.h"

namespace {

class NACT_Sys1 : public NACT {
public:
	NACT_Sys1(const Config& config, const GameId& game_id) : NACT(config, game_id) {}

protected:
	void cmd_branch() override;
	void cmd_open_verb() override;
	void cmd_g() override;
	void cmd_l() override;
	void cmd_p() override;
	void cmd_q() override;
	void cmd_u() override;
	void cmd_y() override;
	void cmd_z() override;
	uint16 cali() override;

	void exec_y(int cmd, int param);

	void wait_impl(int tm) {
		uint32_t dwTime = system3_get_ticks() + tm;
		while (!terminate && system3_get_ticks() < dwTime) {
			sys_sleep(16);
		}
	}

	void wait_keyquit_impl(int tm) {
		Uint32 dwTime = system3_get_ticks() + tm;
		while (!terminate) {
			if (get_key()) {
				while (!terminate) {
					if (!get_key()) {
						break;
					}
					if (dwTime <= system3_get_ticks()) {
						break;
					}
					sys_sleep(16);
				}
				break;
			}
			if (dwTime <= system3_get_ticks()) {
				break;
			}
			sys_sleep(16);
		}
	}

private:
	void cmd_open_obj(int verb);
};

#define WAIT(tm) do { wait_impl(tm); if (terminate) return; } while(0)
#define WAIT_KEYQUIT(tm) do { wait_keyquit_impl(tm); if (terminate) return; } while(0)

void NACT_Sys1::cmd_branch()
{
	int condition = cali();
	int nest = 0;
	bool set_menu = false;

	if(!condition) {
		// 次の'}'命令までスキップする（ネストも考慮する）
		for(;;) {
			uint8 cmd = sco.fetch_command();

			if(cmd == '!') {
				int index = sco.getd();
				if(!(0x80 <= index && index <= 0xbf)) {
					sco.getd();
				}
				cali();
			} else if(cmd == '{') {
				cali();
				nest++;
			} else if(cmd == '}') {
				if(nest) {
					nest--;
				} else {
					break;
				}
			} else if(cmd == '@') {
				sco.getw();
			} else if(cmd == '\\') {
				sco.getw();
			} else if(cmd == '&') {
				cali();
			} else if(cmd == '%') {
				cali();
			} else if(cmd == '$') {
				if(!set_menu) {
					sco.getw();
					set_menu = true;
				} else {
					set_menu = false;
				}
			} else if(cmd == '[') {
				sco.getd();
				sco.getd();
				sco.getw();
			} else if(cmd == ':') {
				cali();
				sco.getd();
				sco.getd();
				sco.getw();
			} else if(cmd == ']') {
				
			} else if(cmd == 'A') {
				
			} else if(cmd == 'F') {
				
			} else if(cmd == 'G') {
				sco.getd();
			} else if(cmd == 'L') {
				sco.getd();
			} else if(cmd == 'P') {
				sco.getd();
			} else if(cmd == 'Q') {
				sco.getd();
			} else if(cmd == 'R') {
				
			} else if(cmd == 'S') {
				sco.getd();
			} else if(cmd == 'U') {
				sco.getd();
				sco.getd();
			} else if(cmd == 'X') {
				sco.getd();
			} else if(cmd == 'Y') {
				cali();
				cali();
			} else if(cmd == 'Z') {
				cali();
				cali();
			} else if (cmd == '\'' || cmd == '"') {  // SysEng
				sco.skip_syseng_string(encoding.get(), cmd);
			} else if (is_message(cmd)) {
				sco.skip(encoding->mblen(cmd) - 1);
			} else {
				sco.unknown_command(cmd);
			}
		}
	}

	TRACE("{%d:", condition);
}

void NACT_Sys1::cmd_open_verb()
{
	// 動詞メニューの表示
	TRACE("open verb-obj menu");
	verb_obj = false;

	// 表示する動詞のチェック
	bool chk[MAX_VERB] = {};
	int page = 0;

	if (game_id.is(GameId::GAKUEN_SENKI))
		menu_window = 1;
	int menu_max = calculate_menu_max(menu_window);

	for (const MenuItem& item : menu_items) {
		chk[item.verb] = true;
	}
	int cnt = std::count(chk, chk + MAX_VERB, true);

top:
	// メニュー項目の準備
	int id[32], index = 0;

	clear_menu_lines();

	if(cnt <= menu_max) {
		// 1ページ内に全て表示できる
		for(int i = 0; i < MAX_VERB; i++) {
			if(chk[i]) {
				add_menu_line(caption_verb[i]);
				id[index++] = i;
			}
		}
	} else {
top2:
		for(int i = page; i < MAX_VERB; i++) {
			if(chk[i]) {
				add_menu_line(caption_verb[i]);
				id[index++] = i;
			}
			page = i + 1;
			if(index == menu_max - 1) {
				break;
			}
		}
		if(index == 0) {
			// 最初のページに戻る
			page = 0;
			goto top2;
		}
		// 次のページを追加
		add_menu_line(strings.next_page);
		id[index++] = -1;
	}

	int selection = menu_select();
	TRACE("System1 verb selection %d", selection);
	if (terminate)
		return;

	if(selection == -1) {
		sco.jump_to(sco.default_addr());
	} else if(id[selection] == -1) {
		goto top;
	} else {
		cmd_open_obj(id[selection]);
	}
	menu_items.clear();
}

void NACT_Sys1::cmd_open_obj(int verb)
{
	int menu_max = calculate_menu_max(menu_window);

	// 目的語メニューの表示
	verb_obj = false;

	// 表示する目的語のチェック
	bool chk[MAX_OBJ] = {};
	int addr[MAX_OBJ], page = 0;

	for (const MenuItem& item : menu_items) {
		if (item.verb == verb) {
			chk[item.obj] = true;
			addr[item.obj] = item.addr;
		}
	}
	int cnt = std::count(chk, chk + MAX_OBJ, true);
	// 目的語がない場合
	if(chk[0] && cnt == 1) {
		sco.jump_to(addr[0]);
		return;
	}
	// 以後、obj=0は戻るとして扱う
	chk[0] = false;
	addr[0] = sco.default_addr();

top:
	// メニュー項目の準備
	int id[32], index = 0;

	clear_menu_lines();

	if(cnt <= menu_max - 1) {
		// 1ページ内に全て表示できる
		for(int i = 0; i < MAX_OBJ; i++) {
			if(chk[i]) {
				add_menu_line(caption_obj[i]);
				id[index++] = i;
			}
		}
		// 戻るを追加
		add_menu_line(strings.back);
		id[index++] = 0;
	} else {
top2:
		for(int i = page; i < MAX_OBJ; i++) {
			if(chk[i]) {
				add_menu_line(caption_obj[i]);
				id[index++] = i;
			}
			page = i + 1;
			if(index == menu_max - 2) {
				break;
			}
		}
		if(index == 0) {
			// 最初のページに戻る
			page = 0;
			goto top2;
		}
		// 戻るを追加
		add_menu_line(strings.back);
		id[index++] = 0;

		// 次のページを追加
		add_menu_line(strings.next_page);
		id[index++] = -1;
	}

	int selection = menu_select();
	TRACE("System1 object selection %d", selection);
	if (terminate)
		return;

	if(selection == -1) {
		sco.jump_to(sco.default_addr());
	} else if(id[selection] == -1) {
		goto top;
	} else {
		sco.jump_to(addr[id[selection]]);
	}
}

void NACT_Sys1::cmd_g()
{
	int page = sco.getd();

	TRACE("G %d:", page);

	load_cg(page, -1);
}

void NACT_Sys1::cmd_l()
{
	int index = sco.getd();

	TRACE("L %d:", index);

	if (1 <= index && index <= 26) {
		// ASLEEP_A.DAT - ASLEEP_Z.DAT
		load(index);
	}
}

void NACT_Sys1::cmd_p()
{
	int param = sco.getd();

	text_style.font_color = (uint8)((param & 0x7) + 16);

	TRACE("P %d:", param);
}

void NACT_Sys1::cmd_q()
{
	static char header[112] = {
		'T', 'h', 'i', 's', ' ', 'i', 's', ' ', 's', 'a', 'v', 'e', ' ', 'd', 'a', 't',
		'a', ' ', 'f', 'o', 'r', ' ', 'S', 'y', 's', 't', 'e', 'm', '1', ' ', ' ', 'U',
		'n', 'i', 'o', 'n', ' ', '[', 'W', 'i', 'n', '9', 'x', '/', 'N', 'T', '4', '0',
		'/', '2', '0', '0', '0', '/', 'X', 'P', '/', 'C', 'E', ']', ' ', 'F', 'o', 'r',
		' ', 'N', 'A', 'C', 'T', '/', 'A', 'D', 'V', ' ', 's', 'y', 's', 't', 'e', 'm',
		' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', '(', 'C', ')', '2', '0', '0',
		'4', ' ', 'A', 'L', 'I', 'C', 'E', '-', 'S', 'O', 'F', 'T', ' ', ' ', ' ', ' '
	};

	int index = sco.getd();

	TRACE("Q %d:", index);

	if (1 <= index && index <= 26) {
		// ASLEEP_A.DAT - ASLEEP_Z.DAT
		save(index, header);
	}
}

void NACT_Sys1::cmd_u()
{
	int page = sco.getd();
	int transparent = sco.getd();

	TRACE("U %d,%d:", page, transparent);

	load_cg(page, transparent);
}

void NACT_Sys1::cmd_y()
{
	int cmd = cali();
	int param = cali();

	TRACE("Y %d,%d:", cmd, param);
	exec_y(cmd, param);
}

void NACT_Sys1::exec_y(int cmd, int param)
{
	switch(cmd) {
	case 0:
		clear_text_window(text_window, true);
		break;
	case 1:
		{
			char buf[16];
			buf[0] = '0' + (int)(param / 10000);
			param %= 10000;
			buf[1] = '0' + (int)(param / 1000);
			param %= 1000;
			buf[2] = '0' + (int)(param / 100);
			param %= 100;
			buf[3] = '0' + (int)(param / 10);
			buf[4] = '0' + (param % 10);
			buf[5] = '\0';

			int p = 0;
			for(;;) {
				if(buf[p] != '0') {
					break;
				}
				p++;
			}
			draw_text(&buf[p < 4 ? p : 4]);
		}
		break;
	case 2:
		for (int i = 0; i <= 16; i++) {
			var[i] = 0;
		}
		break;
	case 3:
		WAIT(param * 1000 / 60);
		break;
	case 4:
		RND = (param == 0 || param == 1) ? 0 : random(param);
		break;
	case 240:  // System3-sdl2 extension
		draw_hankaku = (param == 1) ? true : false;
		break;
	case 253:
		quit(0);
		break;
	case 254:
		RND = 0;
		break;
	case 255:
		quit(NACT_HALT);
		break;
	default:
		WARNING("Unimplemented command: Y %d, %d", cmd, param);
		break;
	}
}

void NACT_Sys1::cmd_z()
{
	int cmd = cali();
	int param = cali();

	TRACE_UNIMPLEMENTED("Z %d,%d:", cmd, param);
}


// 下位関数

uint16 NACT_Sys1::cali()
{
	uint32 cali[256];
	int p = 1;
	bool ok = false;

	while(p > 0) {
		uint8 dat = sco.getd();
		if ((dat != 0x7f && dat < 0x78 || dat >= 0x80) && p >= 256)
			sys_error("cali: stack overflow at %d:%04x", sco.page(), sco.cmd_addr());
		if (dat >= 0x78 && dat <= 0x7e && p < 3)
			sys_error("cali: missing operand at %d:%04x", sco.page(), sco.cmd_addr());

		// 除算はサポートしない？
		if(0x80 <= dat && dat <= 0xbf) {
			cali[p++] = var[dat & 0x3f];
		} else if(0xc0 <= dat && dat <= 0xff) {
			int index = ((dat & 0x3f) << 8) | sco.getd();
			if (index >= MAX_VAR)
				sys_error("cali: invalid variable %d at %d:%04x", index, sco.page(), sco.cmd_addr());
			cali[p++] = var[index];
		} else if(0x00 <= dat && dat <= 0x3f) {
			cali[p++] = ((dat & 0x3f) << 8) | sco.getd();
		} else if(0x40 <= dat && dat <= 0x77) {
			cali[p++] = dat & 0x3f;
		} else if(dat == 0x78) {
			cali[p - 2] = cali[p - 2] * cali[p - 1];
			if (cali[p - 2] > 65535) {
				cali[p - 2] = 65535;
			}
			p--;
		} else if(dat == 0x79) {
			cali[p - 2] = cali[p - 2] + cali[p - 1];
			if (cali[p - 2] > 65535) {
				cali[p - 2] = 65535;
			}
			p--;
		} else if(dat == 0x7a) {
			if(cali[p - 2] > cali[p - 1]) {
				cali[p - 2] = cali[p - 2] - cali[p - 1];
			} else {
				cali[p - 2] = 0;
			}
			p--;
		} else if(dat == 0x7b) {
			cali[p - 2] = (cali[p - 2] == cali[p - 1]) ? 1 : 0;
			p--;
		} else if(dat == 0x7c) {
			cali[p - 2] = (cali[p - 2] < cali[p - 1]) ? 1 : 0;
			p--;
		} else if(dat == 0x7d) {
			cali[p - 2] = (cali[p - 2] > cali[p - 1]) ? 1 : 0;
			p--;
		} else if(dat == 0x7e) {
			cali[p - 2] = (cali[p - 2] != cali[p - 1]) ? 1 : 0;
			p--;
		} else if(dat == 0x7f) {
			if(p == 2) {
				ok = true;
			}
			p = 0;
		}
	}
	if (!ok) {
		sys_error("cali: invalid expression at %d:%04x", sco.page(), sco.cmd_addr());
	}
	return (uint16)(cali[1] & 0xffff);
}

class NACT_LittleVampire : public NACT_Sys1
{
public:
	NACT_LittleVampire(const Config& config, const GameId& game_id)
		: NACT_Sys1(config, game_id) {}

	void opening() override {
		mako->play_music(4);
		load_cg(3, -1);
		WAIT(2000);
		load_cg(38, -1);
		cmd_a();
		draw_box(0);
	}
};

class NACT_GakuenSenki : public NACT_Sys1
{
public:
	NACT_GakuenSenki(const Config& config, const GameId& game_id)
		: NACT_Sys1(config, game_id) {}

	void opening() override {
		mako->set_cd_track(1, 1);
		load_cg(302, -1);
		WAIT(3000);
		load_cg(303, -1);
		WAIT(3000);
		mako->play_music(1);
		load_cg(304, -1);
		WAIT(4000);
	}

	void cmd_g() override {
		int page = sco.getd();
		TRACE("G %d:", page);

		page = (page == 3) ? 94 : page;

		if (enable_graphics)
			load_cg(page, -1);
	}

	void cmd_y() override {
		int cmd = cali();
		int param = cali();
		TRACE("Y %d,%d:", cmd, param);

		switch (cmd) {
		case 1:
			RND = (param == 0 || param == 1) ? 0 : random(param);
			break;
		case 2:
			// Clear variables up to param, though in practice param is always 21.
			for (int i = 0; i <= param; i++) {
				var[i] = 0;
			}
			break;
		case 3:
			{
				char buf[16];
				snprintf(buf, sizeof(buf), "%d", param);
				draw_text(buf);
			}
			break;
		case 4:
			if (param == 0) {
				mako->play_music(1);
			} else {
				mako->stop_music();
			}
			break;
		case 5:
			enable_graphics = (param == 0);
			break;
		case 6:
			// Dummied. 0 - "Display text slowly," 1 - disable.
			break;
		case 7:
			// Dummied. 0 - "Switch to interlace mode," 1 - disable.
			break;
		default:
			WARNING("Unimplemented command: Y %d, %d", cmd, param);
			break;
		}
	}

	void cmd_z() override {
		int cmd = cali();
		int param = cali();
		TRACE("Z %d,%d:", cmd, param);

		if (param != 30 && (param < 34 || param > 46)) {
			if (enable_graphics) {
				load_cg(param + 250, -1);
			}
		}

		// Display the Gakuen Senki party status bar for party members. The Z commands make the slots appear in reverse, so 39 and 45 draw
		// the box for character 1, 38 and 44 draw for character 2, and so on. Z 1, 30: draws the first character slot, which is always occupied.
		//
		// One the actual MSX, this bar was constructed in an irregular fashion. This code constructs a more consistent version, where each square
		// is 35px wide with 2px borders on each side. Since the borders are overlapped, this means each sub-sprite is placed 37px apart.
		else if (param == 46) {
			// Originally this would have loaded Image 296, the party status bar, to the back screen for future reference. However, due to trouble with
			// the palette, I decided to load it before using each subcommand, instead.
			/*ags->dest_screen = SCREEN_BACK;
			  load_cg(296, -1);
			  ags->dest_screen = SCREEN_FRONT;*/
		}
		else if (param == 30) {
			// Load party status bar to the back screen.
			ags->dest_screen = SCREEN_BACK;
			load_cg(296, -1);
			ags->dest_screen = SCREEN_FRONT;

			// Draw Wataru's icon.
			ags->src_screen = SCREEN_BACK;
			ags->copy(10, 182, 48, 224, 7, 210);
			ags->src_screen = SCREEN_FRONT;
		}
		else if (param >= 34 && param <= 39) {
			int x = (39 - param) * 37 + 45;

			// Load party status bar to the back screen.
			ags->dest_screen = SCREEN_BACK;
			load_cg(296, -1);
			ags->dest_screen = SCREEN_FRONT;

			// Draw a blank party icon to init or clear the party box.
			ags->src_screen = SCREEN_BACK;
			ags->copy(269, 182, 307, 224, x, 210);
			ags->src_screen = SCREEN_FRONT;
		} else {
			int x = (45 - param) * 37 + 45;

			// Load party status bar to the back screen.
			ags->dest_screen = SCREEN_BACK;
			load_cg(296, -1);
			ags->dest_screen = SCREEN_FRONT;

			// Draw a party member's icon to the party bar.
			ags->src_screen = SCREEN_BACK;
			ags->copy(x + 2, 182, x + 38, 224, x, 210);
			ags->src_screen = SCREEN_FRONT;
		}
	}

private:
	bool enable_graphics = true;
};

class NACT_Intruder : public NACT_Sys1
{
public:
	NACT_Intruder(const Config& config, const GameId& game_id)
		: NACT_Sys1(config, game_id) {}

	void opening() override {
		load_cg(77, -1);
		WAIT(1667);
		load_cg(74, -1);
	}

	void cmd_g() override {
		int page = sco.getd();
		TRACE("G %d:", page);

		page = (page == 97) ? 96 : (page == 98) ? 97 : page;
		load_cg(page, -1);
		if (page == 94)
			WAIT(400);
		if (page == 81 || page == 82)
			map_page = page;
	}

	void cmd_u() override {
		int page = sco.getd();
		int transparent = sco.getd();
		TRACE("U %d,%d:", page, transparent);

		load_cg(page, 11);
		if (page == 5)
			WAIT(400);
	}

	void cmd_y() override {
		int cmd = cali();
		int param = cali();
		TRACE("Y %d,%d:", cmd, param);

		switch (cmd) {
		case 0:
			clear_text_window(text_window, true);
			break;
		case 1:
			if (show_push) {
				draw_push(text_window);
			}
			for (;;) {
				if (terminate) {
					return;
				}
				if (get_key()) {
					break;
				}
				sys_sleep(16);
			}
			sys_sleep(100);
			wait_key_release(0x1f);
			clear_text_window(text_window, true);
			break;
		case 2:
			if (param == 0) {
				quit(NACT_HALT);
			} else {
				WAIT(100);
			}
			break;
		case 3:
			WAIT(param * 1000);
			break;
		case 255:
			quit(NACT_HALT);
			break;
		default:
			WARNING("Unimplemented command: Y %d, %d", cmd, param);
			break;
		}
	}

	void cmd_z() override {
		int cmd = cali();
		int param = cali();
		TRACE("Z %d,%d:", cmd, param);

		if (cmd == 1 && 1 <= param && param <= 4) {
			const char* buf[4] = {
				"\x81\x83", // "＜" in SJIS
				"\x81\xC8", // "∧" in SJIS
				"\x81\x84", // "＞" in SJIS
				"\x81\xC9", // "∨" in SJIS
			};

			// 矢印を消去する
			if (map_page) {
				load_cg(map_page, -1);
				if (paint_x) {
					ags->paint(paint_x, paint_y * 2, 2 + 16);
				}
			}

			// 矢印を表示する
			SDL_Point orig_pos = text_pos;
			int orig_color = text_style.font_color;
			text_style.font_size = 24;
			text_style.font_color = 16;

			text_pos.x = 456;
			text_pos.y = 103;
			draw_text(buf[param - 1]);

			text_pos = orig_pos;
			text_style.font_size = 16;
			text_style.font_color = orig_color;
		} else if (cmd == 2) {
			if (param == 0) {
				// Clear the screen
				ags->box_fill(SCREEN_FRONT, 0, 0, 640, 400, 0);
			} else {
				// Restore the screen
				load_cg(74, 8);
				load_cg(81, -1);
				map_page = 81;
			}
		} else if (cmd == 3) {
			RND = (param == 0 || param == 1) ? 0 : random(param);
		} else if (460 <= cmd && cmd <= 625 && 20 <= param && param <= 55) {
			if (paint_x) {
				ags->paint(paint_x, paint_y * 2, 5 + 16);
			}
			ags->paint(cmd, param * 2, 2 + 16);
			paint_x = cmd;
			paint_y = param;
		} else {
			paint_x = 0;
		}
	}

private:
	int paint_x = 0;
	int paint_y = 0;
	int map_page = 0;
};

class NACT_Crescent : public NACT_Sys1
{
public:
	NACT_Crescent(const Config& config, const GameId& game_id)
		: NACT_Sys1(config, game_id) {}

	void opening() override {
		mako->play_music(2);
		load_cg(1, -1);
		WAIT(3000);
		load_cg(81, -1);
	}

	void cmd_y() override {
		int cmd = cali();
		int param = cali();

		TRACE("Y %d,%d:", cmd, param);

		switch (cmd) {
		case 2:
			for (int i = 39; i <= 48; i++) {
				var[i] = 0;
			}
		default:
			exec_y(cmd, param);
			break;
		}
	}

	void cmd_z() override {
		cmd_y();
	}
};

class NACT_Tengu : public NACT_Sys1
{
public:
	NACT_Tengu(const Config& config, const GameId& game_id)
		: NACT_Sys1(config, game_id) {}

	void cmd_y() override {
		int cmd = cali();
		int param = cali();

		TRACE("Y %d,%d:", cmd, param);

		switch (cmd) {
		case 130:
			WAIT(2000);
			load_cg(180, -1);

			WAIT(2000);
			draw_box(0);
			ags->dest_screen = SCREEN_BACK;
			load_cg(173, -1);
			ags->dest_screen = SCREEN_FRONT;
			ags->gcopy(0x1ecd, 0x3a2a, 8, 60, 3);
			WAIT(667);
			ags->gcopy(0x1b65, 0x262e, 8, 60, 3);
			ags->gcopy(0x2e25, 0x38ee, 7, 9, 3);
			WAIT(667);
			ags->gcopy(0x1914, 0x1914, 8, 63, 3);
			WAIT(667);
			ags->gcopy(0x182c, 0x182c, 7, 50, 3);
			WAIT(667);
			ags->gcopy(0x0000, 0x1ecd, 32, 60, 1);
			WAIT(667);
			for (int i = 12; i <= 57; i++) {
				ags->gcopy(i + 0x2306, i + 0x2306, 1, 165, 3);
			}
			WAIT_KEYQUIT(6000);
			draw_box(param);
			break;
		default:
			exec_y(cmd, param);
			break;
		}
	}

	void cmd_z() override {
		int cmd = cali();
		int param = cali();

		TRACE("Z %d,%d:", cmd, param);

		switch (cmd) {
		case 10:
			// nop
			break;
		case 20:
			if (param == 20) {
				ags->gcopy(8, 8, 46, 144, 2);
			} else if (param == 21) {
				ags->gcopy(8, 8, 46, 144, 3);
			}
			break;
		default:
			WARNING("Unimplemented command: Z %d, %d", cmd, param);
			break;
		}
	}
};

class NACT_DPS : public NACT_Sys1
{
public:
	NACT_DPS(const Config& config, const GameId& game_id)
		: NACT_Sys1(config, game_id) {
		text_refresh = false;
		tvar[0] = strings.dps_custom;
		tvar[1] = strings.dps_linus;
		tvar[2] = strings.dps_katsumi;
		tvar[3] = strings.dps_yumiko;
		tvar[4] = strings.dps_itsumi;
		tvar[5] = strings.dps_hitomi;
		tvar[6] = strings.dps_mariko;
	}

	void cmd_y() override {
		int cmd = cali();
		int param = cali();

		TRACE("Y %d,%d:", cmd, param);

		switch (cmd) {
		case 2:
			for(int i = 0; i <= 20; i++) {
				var[i] = 0;
			}
			break;
		case 7:
			if (param == 1) {
				ags->box_fill(SCREEN_FRONT, 40, 8, 598, 270, 0);
			}
			break;
		case 255:
			quit(0);
			break;
		default:
			exec_y(cmd, param);
			break;
		}
	}
};

// Toushin Hint uses screen control commands absent from generic System 1.
class NACT_ToushinHint final : public NACT_Sys1 {
	int map_x = 0, map_y = 0;
	int floor = -1;
	int border_cell = 0;
	int sprite_direction = 2;
	int sprite_phase = 0;
	int menu_coord_index = 0, text_coord_index = 0;
	// ADV.COM 2FE3/2FEC and 30D5 hold text timing and bar limits.
	int text_wait_mode = 0, text_wait_frames = 1;
	unsigned bar_limit = 0;

	int menu_coords[4] = {55, 1, 78, 7};
	int text_coords[4] = {1, 15, 1, 18};
	bool intro_played = false;
	bool status_visible = false;
	bool reward_pending = false;
	int reward_exp = -1, reward_total = 0, reward_gold = 0, reward_balance = 0;
	Dri maps;
	std::vector<uint8_t> map;
	std::vector<uint8_t> tile_table;
	std::vector<uint8_t> explored;
	std::map<int, std::vector<uint8_t>> saved_maps, saved_exploration;
	bool overview_dirty = false;
	CG tile_sheet;

	// ADV.COM 2d8a: status labels and values use 80-column text VRAM.
	void draw_status(bool labels, bool values) {
		auto text_at = [&](int col, int row, std::u16string_view text, uint8 color) {
			ags->draw_text(SCREEN_FRONT, col * 8, row * 20, text, 16, color);
		};
		if (labels) {
			ags->box_fill(SCREEN_FRONT, 520, 220, 615, 279, 0);
			// Status occupies text rows 11 through 13.
			ags->box_line(SCREEN_FRONT, 512, 215, 624, 285, 23);
			ags->box_line(SCREEN_FRONT, 515, 218, 621, 282, 23);
			text_at(65, 11, u"体力", 29);
			text_at(65, 12, u"気力", 29);
			text_at(73, 11, u"/", 29);
			text_at(73, 12, u"/", 29);
			text_at(65, 13, u"Gold", 30);
		}
		if (values) {
			auto number = [&](int col, int row, unsigned value, int width, uint8 color) {
				// Clear the previous digits before repainting the text.
				ags->box_fill(SCREEN_FRONT, col * 8, row * 20, (col + width) * 8 - 1, row * 20 + 17, 0);
				char16_t digits[5];
				for (int i = width - 1; i >= 0; --i) {
					digits[i] = char16_t(u'0' + value % 10);
					value /= 10;
				}
				for (int i = 0; i < width; ++i)
					text_at(col + i, row, std::u16string_view(digits + i, 1), color);
			};
			number(70, 11, var[26], 3, 23);
			number(74, 11, var[27], 3, 23);
			number(70, 12, var[28], 3, 23);
			number(74, 12, var[29], 3, 23);
			number(72, 13, var[30], 5, 23);
		}
	}

	// The battle script prints its rewards before returning to the map.
	// Keep that final message visible even if a text page break cleared it.
	void restore_reward_message() {
		if (!reward_pending) return;
		reward_pending = false;
		clear_text_window(text_window, true);
		const Window& w = text_w[text_window - 1];
		int y = w.sy + 2;
		auto digits = [](int n) {
			std::string ascii = std::to_string(n);
			return std::u16string(ascii.begin(), ascii.end());
		};
		auto line = [&](const std::u16string& text) {
			ags->draw_text(SCREEN_FRONT, w.sx, y, text, 16, text_style.font_color);
			y += std::max(16, text_style.font_size) + text_style.line_space;
		};
		if (reward_exp >= 0)
			line(u"戦士経験値を" + digits(reward_exp) + u"ポイント手に入れた。（戦士経験値：" + digits(reward_total) + u"）");
		line(u"そして、" + digits(reward_gold) + u"GOLDを拾った。（GOLD：" + digits(reward_balance) + u"）");
		reset_text_pos(w.sx, y);
		reward_exp = -1;
	}

	void draw_overview_cell(int x, int y, unsigned cell) {
		unsigned index = cell * 4;
		if (index + 1 >= tile_table.size()) return;
		uint8 color = (tile_table[index + 1] + 1) & 15;
		int dx = 251 + 2 * x, dy = 32 + 2 * y;
		for (int j = 0; j < 2; ++j)
			for (int i = 0; i < 2; ++i)
				ags->set_pixel(SCREEN_FRONT, dx + i, dy + j, color);
	}


	void draw_map() {
		if (map.size() < 10000 || tile_table.empty() || !tile_sheet)
			return;
		SDL_Surface* sheet = tile_sheet.surface();
		ags->box_fill(SCREEN_FRONT, 32, 32, 207, 207, 0);
		for (int row = 0; row < 11; ++row) {
			for (int col = 0; col < 11; ++col) {
				int x = int(var[21]) + col - 5;
				int y = int(var[22]) + row - 5;
				unsigned cell = (x < 0 || y < 0 || x >= 100 || y >= 100)
					? border_cell : map[y * 100 + x];
				unsigned index = cell * 4;
				if (index + 3 >= tile_table.size())
					continue;
				// ADV.COM 1c40 uses the first byte plus 16 as the
				// index into the 16-column tile sheet extracted from G 37.
				unsigned tile = unsigned(tile_table[index]) + 16;
				int sx = (tile % 16) * 16, sy = (tile / 16) * 16;
				if (sx + 16 > sheet->w || sy + 16 > sheet->h)
					continue;
				for (int py = 0; py < 16; ++py)
					for (int px = 0; px < 16; ++px)
						ags->set_pixel(SCREEN_FRONT, 32 + col * 16 + px,
							32 + row * 16 + py, surface_line(sheet, sy + py)[sx + px]);
			}
		}
		ags->invalidate_screen(32, 32, 176, 176);
		// The front-facing shield sprite is the third tile in G 37.
		// Sample the sheet's background index so palette changes preserve transparency.
		const int sprite_x = (sprite_direction + sprite_phase) * 16;
		const uint8 sprite_key = surface_line(sheet, 0)[0];
		for (int py = 0; py < 16; ++py) {
			for (int px = 0; px < 16; ++px) {
				uint8 color = surface_line(sheet, py)[sprite_x + px];
				if (color != sprite_key)
					ags->set_pixel(SCREEN_FRONT, 112 + px, 112 + py, color);
			}
		}
		ags->invalidate_screen(112, 112, 16, 16);
		// Restore the explored overview after Y 34 or a graphics change.
		if (overview_dirty && explored.size() == 10000) {
			for (int y = 0; y < 100; ++y)
				for (int x = 0; x < 100; ++x)
					if (explored[y * 100 + x])
						draw_overview_cell(x, y, map[y * 100 + x]);
			overview_dirty = false;
		}
		for (int row = 0; row < 11; ++row) {
			for (int col = 0; col < 11; ++col) {
				int x = int(var[21]) + col - 5;
				int y = int(var[22]) + row - 5;
				if (x < 0 || y < 0 || x >= 100 || y >= 100) continue;
				if (explored.size() == 10000) explored[y * 100 + x] = 1;
				unsigned cell = row == 5 && col == 5 ? 0 : map[y * 100 + x];
				draw_overview_cell(x, y, cell);
			}
		}
		ags->invalidate_screen(251, 32, 200, 200);
		// Graphics clears do not preserve the original text VRAM.
		if (status_visible) draw_status(true, true);
		restore_reward_message();
		// Restore the message frame without clearing the text inside it.
		const Window& message = text_w[text_window - 1];
		if (message.frame) {
			int left = std::max(0, message.sx - 8);
			int top = std::max(0, message.sy - 8);
			int right = std::min(639, message.ex + 8);
			int bottom = std::min(399, message.ey + 8);
			for (int inset : {1, 2, 4})
				ags->box_line(SCREEN_FRONT, left + inset, top + inset,
					right - inset, bottom - inset, text_style.frame_color);
		}
	}

	// ADV.COM 1950: move until an action, an event tile, or the time limit.
	void move_map() {
		if (map.size() < 10000 || tile_table.size() < 600) {
			var[0] = 0;
			return;
		}
		int x = std::min<int>(var[21], 99);
		int y = std::min<int>(var[22], 99);
		sprite_direction = var[24] <= 7 ? (var[24] & 6) : 2;
		sprite_phase = 0;
		// ADV.COM 1afc: after four steps, roll on every subsequent step
		// against the increasing encounter counter.
		toushin_map::Encounter encounter{var[23]};
		uint32_t next_move = SDL_GetTicks();
		int result = 0, last_cell = map[y * 100 + x];
		var[21] = x;
		var[22] = y;
		draw_map();
		while (!terminate) {
			uint8 key = get_key(false);
			if (key & 0x10) {
				// A held click must produce only one inspection message.
				wait_key_release(0x10);
				clear_text_window(text_window, true);
				result = 11;
				break;
			}
			if (key & 0x60) { result = 0; break; }
			if (!(key & 15)) {
				next_move = SDL_GetTicks();
				sys_sleep(16);
				continue;
			}
			if (static_cast<int32_t>(SDL_GetTicks() - next_move) < 0) {
				sys_sleep(16);
				continue;
			}
			auto step = toushin_map::step(map, tile_table, x, y, key, sprite_direction);
			sprite_direction = step.direction;
			bool moved = step.moved;
			if (moved) {
				x = step.x;
				y = step.y;
				last_cell = step.cell;
			}
			sprite_phase ^= 1;
			var[21] = x;
			var[22] = y;
			var[24] = sprite_direction;
			draw_map();
			if (moved) {
				// The script expects the event code in byte 3, while
				// VAR25 receives the actual tile number.
				int event = toushin_map::event_code(tile_table, last_cell);
				if (event) { result = event; break; }
				if (encounter.needs_roll() && encounter.triggers(random(1000))) {
					// Message used by the original monster event in ADISK.DAT.
					clear_text_window(text_window, true);
					draw_text("\x83\x82\x83\x93\x83\x58\x83\x5e\xb0\x82\xaa\x8c\xbb\xdc\xda\xc0\xa1");
					cmd_a();
					result = 10;
					break;
				}
			}
			next_move = SDL_GetTicks() + 110;
			sys_sleep(16);
		}
		TRACE("Toushin map %d,%d -> %d (tile %d)", x, y, result, last_cell);
		var[0] = result;
		var[21] = x;
		var[22] = y;
		var[24] = sprite_direction;
		var[25] = last_cell;
	}

public:
	NACT_ToushinHint(const Config& config, const GameId& id) : NACT_Sys1(config, id) {}

	void cmd_u() override {
		int page = sco.getd();
		int mode = sco.getd();
		TRACE("U %d,%d:", page, mode);
		// GL3.COM 03ac masks pixels with plane bits 0111.
		// Toushin's U commands use this driver mode for enemy sprites.
		load_cg(page, 7);
	}

	void cmd_g() override {
		int page = sco.getd();
		load_cg(page, -1);
		overview_dirty = true;
	}

	void opening() override {
		// Page 0 is also the return target of the disk's subgames.
		// Discard their map state before the main menu initializes again.
		floor = -1;
		map.clear();
		explored.clear();
		saved_maps.clear();
		saved_exploration.clear();
		overview_dirty = false;
		map_x = map_y = border_cell = 0;
		sprite_direction = 2;
		sprite_phase = 0;
		status_visible = reward_pending = false;
		text_wait_mode = 0;
		text_wait_frames = 1;
		bar_limit = 0;
		reward_exp = -1;
		menu_coord_index = text_coord_index = 0;
		init_windows();
		if (intro_played)
			return;
		intro_played = true;
		ags->box_fill(SCREEN_FRONT, 0, 0, 639, 399, 0);
		// ADV.COM 2205 loads G 174, the original title image.
		load_cg(174, -1);
		mako->stop_music();
		mako->play_music(1);
		bool skipped = false;
		while (!terminate && !skipped) {
			ags->box_fill(SCREEN_FRONT, 0, 240, 639, 351, 0);
			uint32_t next_step = SDL_GetTicks();
			for (const char16_t* line : toushin_intro_lines) {
				if (terminate || (get_key(false) & 0x10)) { skipped = true; break; }
				// Move the existing lines upward before introducing a complete line.
				for (int step = 0; step < 16 && !terminate; ++step) {
					if (get_key(false) & 0x10) { skipped = true; break; }
					for (int y = 240; y < 351; ++y)
						for (int x = 0; x < 640; ++x)
							ags->set_pixel(SCREEN_FRONT, x, y,
								ags->get_pixel(SCREEN_FRONT, x, y + 1));
					ags->box_fill(SCREEN_FRONT, 0, 351, 639, 351, 0);
					ags->invalidate_screen(0, 240, 640, 112);
					// Schedule against the previous deadline so rendering time
					// does not accumulate on every scanline.
					next_step += 110;
					int32_t remaining = static_cast<int32_t>(next_step - SDL_GetTicks());
					if (remaining > 0)
						sys_sleep(remaining);
				}
				if (skipped || terminate) break;
				int x = line == toushin_intro_lines[0] ? 240 : 64;
				// Rasterize offscreen and copy only the 16 scanlines of the
				// scrolling row. Font descenders must not remain below it.
				ags->box_fill(SCREEN_BACK, 0, 0, 639, 47, 0);
				ags->draw_text(SCREEN_BACK, x, 16, line, 16, 15);
				for (int y = 0; y < 16; ++y)
					for (int px = 0; px < 640; ++px)
						ags->set_pixel(SCREEN_FRONT, px, 336 + y,
							ags->get_pixel(SCREEN_BACK, px, 16 + y));
				ags->invalidate_screen(0, 336, 640, 16);
			}
			// Wait for the next FM loop after the text has finished.
			mako->wait_for_next_music_loop();
			while (!terminate && !skipped && mako->check_music()) {
				if (get_key(false) & 0x10) { skipped = true; break; }
				sys_sleep(16);
			}
			if (!terminate && !skipped) {
				// Restart both together at the beginning of the next cycle.
				mako->stop_music();
				mako->play_music(1);
			}
		}
		// Avoid carrying the skip key into the scenario.
		wait_key_release(0x10);
		ags->box_fill(SCREEN_FRONT, 0, 0, 639, 399, 0);
	}

	void cmd_z() override {
		int x = cali(), y = cali() * 2;
		map_x = x;
		map_y = y / 2;
	}

	void cmd_a() override {
		// ADV.COM 0D43 waits the configured number of retraces before
		// the ordinary key wait when Y 12 enables the delay.
		if (text_wait_mode)
			sys_sleep(text_wait_frames * 1000 / 60);
		NACT::cmd_a();
	}

	void flash_battle_palette() {
		// ADV.COM 3158: temporarily write FFFh to entries 8..14,
		// wait five and three retraces, and restore the palette.
		auto palette = ags->get_screen_palette();
		for (int frames : {5, 3}) {
			for (int i = 8; i <= 14; ++i)
				ags->set_palette(i, 15, 15, 15);
			sys_sleep(frames * 1000 / 60);
			for (int i = 8; i <= 14; ++i)
				ags->set_palette(i, (palette[i] >> 20) & 15,
					(palette[i] >> 12) & 15, (palette[i] >> 4) & 15);
			ags->update_screen();
		}
	}

	void draw_battle_bar(unsigned value) {
		// ADV.COM 30D5: Y 28 supplies the maximum. With no
		// maximum, Y 27 leaves the screen unchanged.
		if (!bar_limit) return;
		int width = std::min<uint64_t>(0x129, uint64_t(0x129) * value / bar_limit);
		// ADV.COM 30F3 uses (191,263)-(488,272).
		ags->box_fill(SCREEN_FRONT, 191, 263, 488, 272, 2);
		if (width)
			ags->box_fill(SCREEN_FRONT, 191, 263, 191 + width, 272, 3);
	}

	void cmd_y() override {
		int cmd = cali();
		int param = cali();
		TRACE("Y %d,%d:", cmd, param);
		// ADISK.DAT page 15 prints the XP amount at 0fd2 and
		// finishes the gold message before Y 9,0 at 103d.
		if (sco.page() == 15) {
			int addr = sco.cmd_addr();
			if (cmd == 27 && addr == 0x000c) {
				reward_exp = -1;
				reward_pending = false;
			} else if (cmd == 1 && addr == 0x0fd2) {
				reward_exp = param;
				reward_total = var[40];
			} else if (cmd == 9 && param == 0 && addr == 0x103d) {
				reward_gold = var[131];
				reward_balance = var[30];
				reward_pending = true;
			}
		}
		switch (cmd) {
		case 5:
			// ADV.COM 2D1B enables the CG cache on zero and
			// preloads a CG on nonzero values. CGs are loaded on
			// demand by AGS, so neither operation changes the screen.
			break;
		case 12:
			text_wait_mode = param;
			break;
		case 13:
			text_wait_frames = param ? (param - 1) * 15 + 1 : 1;
			break;
		case 21:
		case 22:
		case 23:
		case 24:
			// ADV.COM 301A..3045 preloads CG, music and map
			// pages. Assets are loaded when requested by the engine.
			break;
		case 27:
			draw_battle_bar(param);
			break;
		case 28:
			// ADV.COM 3143 sets the maximum and falls through to Y 27.
			bar_limit = param;
			draw_battle_bar(param);
			break;
		case 29:
			flash_battle_palette();
			break;
		case 39:
			// ADV.COM 331B returns immediately.
			break;
		case 30:
			if (sco.page() == 1) {
				// Answer scenes load an independent map even if the floor
				// number matches the preceding illustration.
				floor = param;
				maps.open("CMAP.DAT");
				map = maps.load(param);
				explored.assign(10000, 0);
				ags->box_fill(SCREEN_FRONT, 251, 32, 450, 231, 0);
				sprite_direction = 2;
				sprite_phase = 0;
			} else if (floor != param || map.empty()) {
				if (floor >= 0 && map.size() >= 10000) {
					saved_maps[floor] = map;
					saved_exploration[floor] = explored;
				}
				floor = param;
				if (saved_maps.count(param)) {
					map = saved_maps[param];
					explored = saved_exploration[param];
				} else {
					maps.open("CMAP.DAT");
					map = maps.load(param);
					explored.assign(10000, 0);
				}
			}
			overview_dirty = true;
			if (tile_table.empty()) {
				auto file = FILEIO::open("GUNT1.DAT", FILEIO_READ_BINARY);
				if (file) {
					tile_table.resize(600);
					file->read(tile_table.data(), tile_table.size());
				}
			}
			if (!tile_sheet)
				tile_sheet = ags->load_cg_surface(37, -1, CG_EXTRACT_CG);
			break;
		case 31:
			// ADV.COM 31ce: tile used outside the map.
			border_cell = param & 255;
			break;
		case 32:
			move_map();
			break;
		case 33:
			// ADV.COM 3234: write one map byte at the Z coordinate.
			if (map_x >= 0 && map_x < 100 && map_y >= 0 && map_y < 100 &&
			    map.size() >= 10000)
				map[map_y * 100 + map_x] = static_cast<uint8>(param);
			break;
		case 34:
			// Answer illustrations clear the previous overview. During
			// gameplay, keep exploration across battle/event screen changes.
			if (sco.page() == 1)
				explored.assign(10000, 0);
			overview_dirty = true;
			ags->box_fill(SCREEN_FRONT, 0, 0, 479, 239, 0);
			break;
		case 36:
			// ADV.COM 32a5: replace all occurrences of Z x with Z y.
			if (map_x >= 0 && map_x <= 255 && map_y >= 0 && map_y <= 255 && map.size() >= 10000)
				for (int i = 0; i < 10000; ++i)
					if (map[i] == map_x) map[i] = static_cast<uint8>(map_y);
			break;
		case 37:
			draw_map();
			break;
		case 9:
			// ADV.COM 3840 records whether the status panel is enabled.
			if (param == 1) {
				status_visible = true;
				draw_status(true, true);
			} else if (param == 2) {
				status_visible = false;
				ags->box_fill(SCREEN_FRONT, 512, 215, 624, 285, 0);
			} else if (param == 0 && status_visible) {
				draw_status(false, true);
			}
			break;
		case 7:
			// ADV.COM clears the graphics area and rebuilds the enabled
			// status panel immediately, including after skill effects.
			if (param == 0) {
				ags->box_fill(SCREEN_FRONT, 0, 0, 631, 299, 0);
				overview_dirty = true;
				if (status_visible) draw_status(true, true);
			} else {
				draw_box(param);
			}
			break;
		case 25:
		case 26: {
			// ADV.COM 3050/308b accepts four successive window coordinates.
			int& index = cmd == 25 ? menu_coord_index : text_coord_index;
			int* coords = cmd == 25 ? menu_coords : text_coords;
			if (!param) { index = 0; break; }
			coords[index++] = param;
			if (index == 4) {
				index = 0;
				int x = std::clamp(coords[0] * 8, 0, 632);
				int y = std::clamp(coords[1] * 20, 0, 380);
				int right = std::clamp(coords[2] * 8, x, 639);
				int bottom = std::clamp(coords[3] * 20 + 7, y, 399);
				if (cmd == 25)
					menu_w[0].reset(x, y, right, bottom, true, true);
				else
					text_w[0].reset(x, y, right, bottom, true, false);
			}
			break;
		}
		case 40:
			fade_in(param * 16 * 1000 / 60);
			break;
		case 41:
			fade_out(param * 16 * 1000 / 60, false);
			break;
		default:
			exec_y(cmd, param);
			break;
		}
	}
};

class NACT_Rance2 : public NACT_Sys1
{
public:
	NACT_Rance2(const Config& config, const GameId& game_id)
		: NACT_Sys1(config, game_id) {}

	void cmd_g() override {
		NACT_Sys1::cmd_g();
		last_paint_x = -1;
		last_paint_y = -1;
	}

	void cmd_y() override {
		int cmd = cali();
		int param = cali();

		TRACE("Y %d,%d:", cmd, param);

		switch (cmd) {
		case 7:
			// ADV.COM 392C and 3955 use inclusive PC-98 coordinates.
			if (param == 6) {
				ags->box_fill(SCREEN_FRONT, 0, 0, 422, 276, 0);
			} else if (param == 7) {
				ags->box_fill(SCREEN_FRONT, 0, 0, 639, 399, 0);
			} else if (param == 4) {
				ags->box_fill(SCREEN_FRONT, 248, 149, 415, 272, 0);
			} else if (param == 0) {
				// Reset the original palette timing state without clearing.
			}
			break;
		case 12:
			// Y 12, 0: is supposed to activate an automatic text
			// progression feature, but it doesn't seem to work on the
			// PC-98?
			break;
		case 13:
			// Sets the speed of the auto text progression feature (Y 12).
			// The options in Rance 2 are 1 (the fastest), 5, and 10 (the
			// slowest). Not available in the Hint Disk.
			break;
		case 20:
			load_cg(param, -1);
			break;
		default:
			exec_y(cmd, param);
			break;
		}
	}

	void cmd_z() override {
		int x = cali();
		int y = cali();

		TRACE("Z %d,%d:", x, y);

		if (last_paint_x != -1)
			ags->paint(last_paint_x, last_paint_y, 0);
		ags->paint(x, y, 3);
		last_paint_x = x;
		last_paint_y = y;
	}

private:
	int last_paint_x = -1, last_paint_y = -1;
};

}  // namespace

// static
NACT* NACT::create_system1(const Config& config, const GameId& game_id)
{
	if (game_id.is_system1_dps())
		return new NACT_DPS(config, game_id);
	switch (game_id.game) {
	case GameId::LITTLE_VAMPIRE:
		return new NACT_LittleVampire(config, game_id);
	case GameId::GAKUEN_SENKI:
		return new NACT_GakuenSenki(config, game_id);
	case GameId::INTRUDER:
		return new NACT_Intruder(config, game_id);
	case GameId::CRESCENT:
		return new NACT_Crescent(config, game_id);
	case GameId::TENGU:
		return new NACT_Tengu(config, game_id);
	case GameId::TOUSHIN_HINT:
		return new NACT_ToushinHint(config, game_id);
	case GameId::RANCE2:
	case GameId::RANCE2_HINT:
		return new NACT_Rance2(config, game_id);
	default:
		return new NACT_Sys1(config, game_id);
	}
}
