/*
	ALICE SOFT SYSTEM2 for Win32

	Super D.P.S. - Dream Program System

	[ NACT - command ]
*/

#include "nact.h"
#include "ags.h"
#include "mako.h"
#include "msgskip.h"
#include "game_id.h"
#include "fileio.h"
#include "encoding.h"
#include "texthook.h"
#include <cstdlib>
#ifdef SYSTEM3_LIBRETRO
#include "libretro_engine.h"
#endif

namespace {

class NACT_Sys2 : public NACT {
public:
	NACT_Sys2(const Config& config, const GameId& game_id);

protected:
	void cmd_branch() override;
	void cmd_open_verb() override;
	void cmd_b() override;
	void cmd_d() override;
	void cmd_e() override;
	void cmd_g() override;
	void cmd_h() override;
	void cmd_i() override;
	void cmd_j() override;
	void cmd_k() override;
	void cmd_l() override;
	void cmd_m() override;
	void cmd_n() override;
	void cmd_o() override;
	void cmd_p() override;
	void cmd_q() override;
	void cmd_t() override;
	void cmd_u() override;
	void cmd_v() override;
	void cmd_w() override;
	void cmd_y() override;
	virtual void exec_y(int cmd, int param);
	virtual void select_map(int page) { WARNING("Unimplemented command: Y 30, %d", page); }
	void cmd_z() override;
	uint16 cali() override;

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

NACT_Sys2::NACT_Sys2(const Config& config, const GameId& game_id)
	: NACT(config, game_id)
{
	if (game_id.is(GameId::SDPS_TONO) || game_id.is(GameId::SDPS_KAIZOKU)) {
		box[0] = {0, 40, 8, 598, 271};
	} else if (game_id.is(GameId::PROG_FD)) {
		box[0] = {0, 64, 13, 407, 289};
		box[1] = {0, 24, 298, 111, 390};
		box[2] = {0, 0, 0, 639, 307};
		box[3] = {0, 0, 0, 319, 399};
		box[4] = {0, (16*8), 310, ((77*8)-1), 390};
		box[5] = {0, (4*8), 310, ((76*8)-1), 390};
		box[6] = {0, (2*8), 317, ((56*8)-1), 389};
		box[7] = {15, 64, 13, 407, 289};
		box[8] = {0, 0, 0, 319, 399};
		box[9] = {0, 320, 0, 639, 40};
	}
}

void NACT_Sys2::cmd_branch()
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
				
			} else if(cmd == 'B') {
				cali();
				cali();
				cali();
				cali();
				cali();
				cali();
				cali();
			} else if(cmd == 'D') {
				cali();
				cali();
				cali();
				cali();
				cali();
				cali();
				cali();
				cali();
			} else if(cmd == 'E') {
				cali();
				cali();
				cali();
			} else if(cmd == 'F') {
				
			} else if(cmd == 'G') {
				cali();
			} else if(cmd == 'H') {
				sco.getd();
				cali();
			} else if(cmd == 'I') {
				cali();
				cali();
				if (game_id.is(GameId::RANCE3))
					sco.getd();
				else // DALK, DALK_HINT
					cali();
			} else if(cmd == 'J') {
				cali();
				cali();
			} else if(cmd == 'K') {
				
			} else if(cmd == 'L') {
				sco.getd();
			} else if(cmd == 'M') {
				uint8 val = sco.getd();
				if (val == '\'' || val == '"') {  // SysEng
					sco.skip_syseng_string(encoding.get(), val);
				} else {
					while (val != ':')
						val = sco.getd();
				}
			} else if(cmd == 'N') {
				cali();
				cali();
			} else if(cmd == 'O') {
				cali();
				cali();
				cali();
			} else if(cmd == 'P') {
				sco.getd();
			} else if(cmd == 'Q') {
				sco.getd();
			} else if(cmd == 'R') {
				
			} else if(cmd == 'S') {
				sco.getd();
			} else if(cmd == 'T') {
				cali();
				cali();
				cali();
			} else if(cmd == 'U') {
				cali();
				cali();
			} else if(cmd == 'V') {
				sco.getd();
				for (int i = 0; i < 29; i++)
					cali();
			} else if(cmd == 'W') {
				cali();
				cali();
				cali();
				cali();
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

void NACT_Sys2::cmd_open_verb()
{
	// 動詞メニューの表示
	TRACE("open verb-obj menu");
	verb_obj = false;

	// 表示する動詞のチェック
	bool chk[MAX_VERB] = {};
	int page = 0;

	for (const MenuItem& item : menu_items) {
		chk[item.verb] = true;
	}

	// メニュー項目の準備
	int id[32], index = 0;

	clear_menu_lines();

	for(int i = 0; i < MAX_VERB; i++) {
		if(chk[i]) {
			add_menu_line(caption_verb[i]);
			id[index++] = i;
		}
	}

	int selection = menu_select();
	if (terminate)
		return;

	if(selection == -1) {
		sco.jump_to(sco.default_addr());
	} else {
		cmd_open_obj(id[selection]);
	}
	menu_items.clear();
}

void NACT_Sys2::cmd_open_obj(int verb)
{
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
	// 目的語がない場合
	if(chk[0]) {
		sco.jump_to(addr[0]);
		return;
	}
	// 以後、obj=0は戻るとして扱う
	chk[0] = false;
	addr[0] = sco.default_addr();

	// メニュー項目の準備
	int id[32], index = 0;

	clear_menu_lines();

	for(int i = 0; i < MAX_OBJ; i++) {
		if(chk[i]) {
			add_menu_line(caption_obj[i]);
			id[index++] = i;
		}
	}
	// 戻るを追加
	add_menu_line(strings.back);
	id[index++] = 0;

	int selection = menu_select();
	if (terminate)
		return;

	if(selection == -1) {
		sco.jump_to(sco.default_addr());
	} else {
		sco.jump_to(addr[id[selection]]);
	}
}

void NACT_Sys2::cmd_b()
{
	int cmd = cali();
	int index = cali();
	int p1 = cali();
	int p2 = cali();
	int p3 = cali();
	int p4 = cali();
	int p5 = cali();

	TRACE("B %d,%d,%d,%d,%d,%d,%d:", cmd, index, p1, p2, p3, p4, p5);

	switch (cmd) {
	case 1:
		if (game_id.is(GameId::AYUMI_FD) || game_id.is(GameId::AYUMI_HINT) || game_id.is(GameId::DRSTOP)) {
			p5 = 1;
		}
		menu_w[index - 1].reset(p1 * 8, p2, p3 * 8 - 1, p4, menu_w[index - 1].frame, p5);
		break;
	case 2:
		if (game_id.is(GameId::AYUMI_FD) || game_id.is(GameId::AYUMI_HINT) || game_id.is(GameId::DRSTOP)) {
			p1 = 1;
		}
//		if (game_id.is(GameId::PROG_FD)) {
//			p1 = (index == 1 || index == 3);
//		}
		menu_w[index - 1].frame = p1;
		menu_window = index;
		break;
	case 3:
		text_w[index - 1].reset(p1 * 8, p2, p3 * 8 - 1, p4, text_w[index - 1].frame, p5);
		break;
	case 4:
		if (game_id.is(GameId::AYUMI_FD) || game_id.is(GameId::AYUMI_HINT)) {
			p1 = 1;
			//p5 ? 0 : 1; // 逆？
			p5 = 0;
		} else if (game_id.is(GameId::DRSTOP)) {
			p1 = 1;
		}
		if(p5 == 0) {
			// ウィンドウ退避
//			if (game_id.is(GameId::PROG_FD)) {
//				p1 = (index == 1 || index == 3);
//			} else
			text_w[index - 1].frame = p1;
			open_text_window(index, p4 ? false : true);
			text_window = index;
		} else {
			// ウィンドウ復帰
			close_text_window(index, text_window == index ? true : false);
		}
		break;
	default:
		WARNING("Unimplemented command: B %d,%d,%d,%d,%d,%d,%d:", cmd, index, p1, p2, p3, p4, p5);
		break;
	}
}

void NACT_Sys2::cmd_d()
{
	int p1 = cali();
	int p2 = cali();
	int p3 = cali();
	int p4 = cali();
	int p5 = cali();
	int p6 = cali();
	int p7 = cali();
	int p8 = cali();

	TRACE_UNIMPLEMENTED("D %d,%d,%d,%d,%d,%d,%d,%d:", p1, p2, p3, p4, p5, p6, p7, p8);
}

void NACT_Sys2::cmd_e()
{
	int p1 = cali();
	int p2 = cali();
	int p3 = cali();

	TRACE_UNIMPLEMENTED("E %d,%d,%d:", p1, p2, p3);
}

void NACT_Sys2::cmd_g()
{
	int page = cali();

	TRACE("G %d:", page);

	if (game_id.is(GameId::SDPS_TONO) || game_id.is(GameId::SDPS_KAIZOKU)) {
		if(20 <= page && page <= 100) {
			page--;
		}
	}
	load_cg(page, -1);

	if (game_id.is(GameId::DALK_HINT)) {
		if(page == 3) {
			WAIT(2000);
		}
	} else if (game_id.is(GameId::RANCE3_HINT)) {
		if(page == 25) {
			WAIT(2000);
		}
	}
}

void NACT_Sys2::cmd_h()
{
	int length = sco.getd();
	int val = cali();

	TRACE("H %d,%d:", length, val);

	// 8桁の文字列を生成
	char tmp[8];
	tmp[0] = '0';
	tmp[1] = '0';
	tmp[2] = '0';
	for(int i = 3, ref = 10000; i < 8; i++) {
		tmp[i] = '0' + (int)(val / ref);
		val %= ref;
		ref /= 10;
	}
	for(int i = 0; i < 7; i++) {
		if(tmp[i] != '0')
			break;
		tmp[i] = ' ';
	}

	// 指定した桁数だけ出力
	char string[9];
	int p = 0;
	if(length == 0) {
		for(int i = 0; i < 8; i++) {
			if(tmp[i] != ' ') {
				string[p++] = tmp[i];
			}
		}
	} else {
		for(int i = 8 - length; i < 8; i++) {
			string[p++] = tmp[i];
		}
	}
	string[p++] = '\0';
	draw_text(string);
}

void NACT_Sys2::cmd_i()
{
	int p1 = cali();
	int p2 = cali();
	int p3 = game_id.is(GameId::RANCE3) ? sco.getd() : cali();

	TRACE_UNIMPLEMENTED("I %d,%d,%d:", p1, p2, p3);
}

void NACT_Sys2::cmd_j()
{
	int p1 = cali();
	int p2 = cali();

	TRACE_UNIMPLEMENTED("J %d,%d:", p1, p2);
}

void NACT_Sys2::cmd_k()
{
	// 未使用
	cmd_r();
}

void NACT_Sys2::cmd_l()
{
	int index = sco.getd();

	TRACE("L %d:", index);

	if (1 <= index && index <= 26) {
		// ASLEEP_A.DAT - ASLEEP_Z.DAT
		if (load(index))
			RND = 0;
	}
}

void NACT_Sys2::cmd_m()
{
	char string[33];

	int d = sco.getd();
	if (d == '\'' || d == '"') {  // SysEng
		sco.get_syseng_string(string, sizeof(string), encoding.get(), d);
	} else {
		int p = 0;
		while(d != ':') {
			string[p++] = d;
			d = sco.getd();
		}
		string[p] = '\0';
	}

	TRACE("M %s:", encoding->toUtf8(string).c_str());

	if(1 <= tvar_index && tvar_index <= 10) {
		tvar[tvar_index - 1] = string;
	}
}

void NACT_Sys2::cmd_n()
{
	int p1 = cali();
	int p2 = cali();

	TRACE_UNIMPLEMENTED("N %d,%d:", p1, p2);
}

void NACT_Sys2::cmd_o()
{
	int st = cali();
	int width = cali();
	int height = cali();

	TRACE_UNIMPLEMENTED("O %d,%d,%d:", st, width, height);

#if 0
	// white mesh
	int sx = (st % 80) * 8;
	int sy = (int)(st / 80);
	ags->draw_mesh(sx, sy, width, height);
#endif
}

void NACT_Sys2::cmd_p()
{
	int param = sco.getd();

	if (game_id.is(GameId::RANCE3_HINT)) {
		// ADV.COM writes P's raw value to the four graphics planes.
		text_style.font_color = (uint8)(param & 0x0f);
	} else if (!game_id.is(GameId::YAKATA2) && !game_id.is(GameId::DALK_HINT)) {
		text_style.font_color = (uint8)((param & 0x7) + 16);
	}

	TRACE("P %d:", param);
}

void NACT_Sys2::cmd_q()
{
	static char header[112] = {
		'T', 'h', 'i', 's', ' ', 'i', 's', ' ', 's', 'a', 'v', 'e', ' ', 'd', 'a', 't',
		'a', ' ', 'f', 'o', 'r', ' ', 'S', 'y', 's', 't', 'e', 'm', '2', ' ', ' ', 'U',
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
		RND = 1;
	}
}

void NACT_Sys2::cmd_t()
{
	int p1 = cali();
	int p2 = cali();
	int p3 = cali();

	TRACE_UNIMPLEMENTED("T %d,%d,%d:", p1, p2, p3);
}

void NACT_Sys2::cmd_u()
{
	int page = cali();
	int transparent = cali();

	TRACE("U %d,%d:", page, transparent);

	load_cg(page, transparent);
}

void NACT_Sys2::cmd_v()
{
	int cmd = sco.getd();
	int p01 = cali();
	int p02 = cali();
	int p03 = cali();
	int p04 = cali();
	int p05 = cali();
	int p06 = cali();
	int p07 = cali();
	int p08 = cali();
	int p09 = cali();
	int p10 = cali();
	int p11 = cali();
	int p12 = cali();
	int p13 = cali();
	int p14 = cali();
	int p15 = cali();
	int p16 = cali();
	int p17 = cali();
	int p18 = cali();
	int p19 = cali();
	int p20 = cali();
	int p21 = cali();
	int p22 = cali();
	int p23 = cali();
	int p24 = cali();
	int p25 = cali();
	int p26 = cali();
	int p27 = cali();
	int p28 = cali();
	int p29 = cali();

	TRACE_UNIMPLEMENTED("V %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d:",
	cmd, p01, p02, p03, p04, p05, p06, p07, p08, p09, p10, p11, p12, p13, p14, p15, p16, p17, p18, p19, p20, p21, p22, p23, p24, p25, p26, p27, p28, p29);
}

void NACT_Sys2::cmd_w()
{
	int sx = cali();
	int sy = cali();
	int ex = cali();
	int ey = cali();

	TRACE("W %d,%d,%d,%d:", sx, sy, ex, ey);

	ags->draw_mesh(sx, sy, ex - sx, ey - sy);
}

void NACT_Sys2::cmd_y()
{
	int cmd = cali();
	int param = cali();
	TRACE("Y %d,%d:", cmd, param);
	exec_y(cmd, param);
}

void NACT_Sys2::exec_y(int cmd, int param)
{
	switch(cmd) {
		case 1:
			clear_text_window(text_window, (param == 0) ? true : false);
			break;
		case 2:
			if(param == 0) {
				for(int i = 1; i <= 20; i++) {
					var[i] = 0;
				}
			} else if(param == 1) {
				for(int i = 21; i <= 40; i++) {
					var[i] = 0;
				}
			} else if(param == 2) {
				for(int i = 41; i <= 56; i++) {
					var[i] = 0;
				}
			}
			break;
		case 3:
			{
				Uint32 dwTime = system3_get_ticks() + param * 1000 / 60;
				for(;;) {
					if(terminate) {
						return;
					}
//					RND = get_key();
//					if(RND && wait_keydown) {
//						break;
//					}
					if(dwTime <= system3_get_ticks()) {
						break;
					}
					sys_sleep(16);
				}
			}
			break;
		case 4:
			RND = (param == 0 || param == 1) ? 0 : random(param);
			break;
		case 7:
			if (!game_id.is(GameId::SDPS_MARIA)) {
				draw_box(param);
			}
			break;
		case 8:
			tvar_index = param;
			break;
		case 10:
			ags->ignore_palette.insert(param);
			break;
		case 14:
			RND = 1;
			break;
		case 25:
			menu_style.font_size = (param == 1) ? 16 : (param == 2) ? 24 : (param == 3) ? 32 : (param == 4) ? 48 : (param == 5) ? 64 : 16;
			break;
		case 26:
			text_style.font_size = (param == 1) ? 16 : (param == 2) ? 24 : (param == 3) ? 32 : (param == 4) ? 48 : (param == 5) ? 64 : 16;
			break;
		case 27:
			{
				int tmp = tvar_index;
				tvar_index = param;
				tvar_maxlen = 8;//param;
				text_dialog();
				tvar_index = tmp;
			}
			break;
		case 30:
			select_map(param);
			break;
		case 40:
		case 42:
			fade_in(param * 16 * 1000 / 60);
			break;
		case 41:
		case 43:
			fade_out(param * 16 * 1000 / 60, cmd == 43);
			break;
		case 221:
		case 222:
		case 223:
		case 224:
		case 225:
		case 226:
		case 227:
		case 228:
		case 229:
			if(1 <= param && param <= 10) {
				draw_text(tvar[param - 1]);
				int padlen = cmd - 220 - encoding->mbslen(tvar[param - 1]);
				if (padlen > 0) {
					char pad[10] = "         ";
					pad[padlen] = '\0';
					draw_text(pad);
				}
			}
			break;
		case 240:  // System3-sdl2 extension
			draw_hankaku = (param == 1) ? true : false;
			break;
		case 252:
			RND = 8;
			break;
		case 253:
			// キーが押されて離されるまで待機
			for(;;) {
				if(terminate) {
					return;
				}
				if(get_key()) {
					break;
				}
				sys_sleep(16);
			}
			sys_sleep(100);
			wait_key_release(0x1f);
			break;
		case 254:
			RND = 0;
			break;
		case 255:
			quit(param == 1 ? NACT_HALT : RND);
			break;
		default:
			WARNING("Unimplemented command: Y %d, %d", cmd, param);
			break;
	}
// Y1
// Y2
// Y3
// Y7
// Y8
// Y11
// Y23
// Y25
// Y26
// Y27
// Y40
// Y50
// Y252
// Y254
// Y255
}

void NACT_Sys2::cmd_z()
{
	int cmd = cali();
	int param = cali();

	TRACE_UNIMPLEMENTED("Z %d,%d:", cmd, param);

// Z1
// Z2
// Z3
// Z4
// Z5
}


// 下位関数

uint16 NACT_Sys2::cali()
{
	uint32 cali[256];
	int p = 1;
	bool ok = false;

	while(p > 0) {
		uint8 dat = sco.getd();

		if(0x80 <= dat && dat <= 0xbf) {
			cali[p++] = var[dat & 0x3f];
		} else if(0xc0 <= dat && dat <= 0xff) {
			cali[p++] = var[((dat & 0x3f) << 8) | sco.getd()];
		} else if(0x00 <= dat && dat <= 0x3f) {
			cali[p++] = ((dat & 0x3f) << 8) | sco.getd();
		} else if(0x40 <= dat && dat <= 0x76) {
			cali[p++] = dat & 0x3f;
		} else if(dat == 0x77) {
			cali[p - 2] = cali[p - 2] * cali[p - 1];
			if (cali[p - 2] > 65535) {
				cali[p - 2] = 65535;
			}
			p--;
		} else if(dat == 0x78) {
			if(cali[p - 1]) {
				cali[p - 2] = cali[p - 2] / cali[p - 1];
			} else {
				// Rance 4 Option ADV.COM 1A9E pushes FFFF on division by zero.
				cali[p - 2] = game_id.is(GameId::RANCE4_OPT) ? 65535 : 0;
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
		}else if(dat == 0x7d) {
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

// Rance III Hint Disk, scenario page 5 (走り女).
class NACT_Rance3Hint final : public NACT_Sys2 {
	static constexpr int side = 100;
	static constexpr int empty = 255;
	std::vector<uint8_t> track, objects;
	CG tiles, pieces;
	uint8 map_border_color = 0;

	void exec_y(int cmd, int param) override {
		switch (cmd) {
		case 6:
			// ADV.COM 14CD manages scenario pages in conventional memory.
			// The engine loads pages on demand.
			return;
		case 20:
			// ADV.COM 42CB copies VRAM planes to a sprite buffer.
			// Race tiles are composed directly into the front surface.
			return;
		case 31:
			// ADV.COM 43DC stores the color used outside the map.
			map_border_color = param & 15;
			return;
		default:
			NACT_Sys2::exec_y(cmd, param);
		}
	}

	void cmd_o() override {
		int start = cali(), width = cali(), height = cali();
		TRACE("O %d,%d,%d:", start, width, height);
		// ADV.COM 07D4 sets the sprite interaction rectangle.
		// The race uses 99,99 as an off-screen sentinel; movement
		// and collision are determined by N and the map data.
	}

	struct Racer {
		uint16 values[28] = {};
		std::string name;
	} racers[4];

	void select_map(int page) override {
		Dri maps;
		maps.open("AMAP.DAT");
		if (page != 1)
			sys_error("Unexpected race map %d", page);
		track = maps.load(page);
		if (track.size() < side * side)
			sys_error("Cannot load race map from AMAP.DAT");
		objects.assign(side * side, empty);
		tiles = ags->load_cg_surface(64, -1, CG_EXTRACT_CG);
		if (!tiles || tiles.width() != 608 || tiles.height() != 64)
			sys_error("Invalid race tiles in ACG.DAT");
		// The object sheet uses its top-left colour as a transparent key.
		pieces = ags->create_offscreen(608, 64);
		ags->blit_cg(pieces, tiles, nullptr, 0, 0);
		sdl::SetSurfaceColorKey(pieces.surface(), true, surface_line(tiles.surface(), 0)[0]);
	}

	void cmd_v() override {
		int mode = sco.getd();
		int slot = cali();
		if (slot < 1 || slot > 4 || mode > 1)
			sys_error("Invalid race record %d,%d", mode, slot);
		auto& racer = racers[slot - 1];
		// V uses variable references for both saving and restoring, with
		// repeated references to VAR24 padding the unused fields.
		for (auto& value : racer.values) {
			int token = sco.getd();
			int index = token & 63;
			if (token >= 0xc0)
				index = index * 256 + sco.getd();
			if (token < 0x80 || index >= MAX_VAR || sco.getd() != 0x7f)
				sys_error("Invalid race variable reference");
			if (mode)
				value = var[index];
			else
				var[index] = value;
		}
		if (mode)
			racer.name = tvar[0];
		else
			tvar[0] = racer.name;
		TRACE("V %d,%d runner=%d x=%d y=%d", mode, slot, var[37], var[30], var[31]);
	}

	void cmd_t() override {
		int x = cali();
		int y = cali();
		int tile = cali();
		if (tile == 254)
			objects.assign(side * side, empty);
		else if (!objects.empty() && x < side && y < side && (tile < 38 || tile == empty))
			objects[y * side + x] = tile;
		TRACE("T %d,%d,%d", x, y, tile);
	}

	void cmd_n() override {
		int x = cali();
		int y = cali();
		var[1] = 20; // wall outside the map
		if (!track.empty() && x < side && y < side) {
			int i = y * side + x;
			var[1] = objects[i] == empty ? track[i] : objects[i];
		}
		TRACE("N %d,%d -> %d", x, y, var[1]);
	}

	void cmd_j() override {
		int cx = cali();
		int cy = cali();
		if (!tiles)
			return;
		// The frame on CG 61 has an 11 by 9 tile opening.
		for (int row = 0; row < 9; ++row) {
			for (int col = 0; col < 11; ++col) {
				int x = cx + col - 5, y = cy + row - 4;
				int dx = 144 + col * 32, dy = 8 + row * 32;
				if (x < 0 || x >= side || y < 0 || y >= side) {
					ags->box_fill(SCREEN_FRONT, dx, dy, dx + 31, dy + 31, map_border_color);
					continue;
				}
				int i = y * side + x;
				int tile = track[i];
				if (tile >= 38) {
					ags->box_fill(SCREEN_FRONT, dx, dy, dx + 31, dy + 31, map_border_color);
					continue;
				}
				SDL_Rect src = {tile % 19 * 32, tile / 19 * 32, 32, 32};
				ags->blit_cg(SCREEN_FRONT, tiles, &src, dx, dy);
				if (objects[i] != empty) {
					int piece = objects[i];
					SDL_Rect overlay = {piece % 19 * 32, piece / 19 * 32, 32, 32};
					ags->blit_cg(SCREEN_FRONT, pieces, &overlay, dx, dy);
				}
			}
		}
		TRACE("J %d,%d", cx, cy);
	}

public:
	using NACT_Sys2::NACT_Sys2;
};

class NACT_Rance4 : public NACT_Sys2 {
public:
	NACT_Rance4(const Config& config, const GameId& game_id)
		: NACT_Sys2(config, game_id) {}

	void cmd_b() override {
		int p1 = sco.getd();
		int p2 = cali();
		TRACE_UNIMPLEMENTED("B %d,%d:", p1, p2);
	}

	void cmd_d() override {
		int p1 = cali();
		int p2 = cali();
		int p3 = cali();
		TRACE_UNIMPLEMENTED("D %d,%d,%d:", p1, p2, p3);
	}

	void cmd_e() override {
		int p1 = cali();
		int p2 = cali();
		int p3 = cali();
		int p4 = cali();
		int p5 = cali();
		int p6 = cali();
		TRACE_UNIMPLEMENTED("E %d,%d,%d,%d,%d,%d:", p1, p2, p3, p4, p5, p6);
	}

	void cmd_i() override {
		int p1 = cali();
		int p2 = cali();
		TRACE_UNIMPLEMENTED("I %d,%d:", p1, p2);
	}

	void cmd_v() override {
		int p1 = sco.getd();
		int p2 = cali();
		TRACE_UNIMPLEMENTED("I %d,%d:", p1, p2);
	}

	void cmd_w() override {
		int p1 = cali();
		int p2 = cali();
		int p3 = cali();
		TRACE_UNIMPLEMENTED("W %d,%d,%d:", p1, p2, p3);
	}

	void cmd_z() override {
		int p1 = cali();
		int p2 = cali();
		int p3 = cali();
		TRACE_UNIMPLEMENTED("Z %d,%d,%d:", p1, p2, p3);
	}

	void cmd_branch() override {
		int condition = cali();
		int nest = 0;
		bool set_menu = false;

		if (!condition) {
			// 次の'}'命令までスキップする（ネストも考慮する）
			for (;;) {
				uint8 cmd = sco.fetch_command();

				if (cmd == '!') {
					int index = sco.getd();
					if (!(0x80 <= index && index <= 0xbf)) {
						sco.getd();
					}
					cali();
				} else if (cmd == '{') {
					cali();
					nest++;
				} else if (cmd == '}') {
					if (nest) {
						nest--;
					} else {
						break;
					}
				} else if (cmd == '@') {
					sco.getw();
				} else if (cmd == '\\') {
					sco.getw();
				} else if (cmd == '&') {
					cali();
				} else if (cmd == '%') {
					cali();
				} else if (cmd == '$') {
					if (!set_menu) {
						sco.getw();
						set_menu = true;
					} else {
						set_menu = false;
					}
				} else if (cmd == '[') {
					sco.getd();
					sco.getd();
					sco.getw();
				} else if (cmd == ':') {
					cali();
					sco.getd();
					sco.getd();
					sco.getw();
				} else if (cmd == ']') {
				} else if (cmd == 'A') {
				} else if (cmd == 'B') {
					sco.getd();
					cali();
				} else if (cmd == 'D') {
					cali();
					cali();
					cali();
				} else if (cmd == 'E') {
					cali();
					cali();
					cali();
					cali();
					cali();
					cali();
				} else if (cmd == 'F') {
				} else if (cmd == 'G') {
					cali();
				} else if (cmd == 'H') {
					sco.getd();
					cali();
				} else if (cmd == 'I') {
					cali();
					cali();
				} else if (cmd == 'J') {
					cali();
					cali();
				} else if (cmd == 'K') {
				} else if (cmd == 'L') {
					sco.getd();
				} else if (cmd == 'M') {
					uint8 val = sco.getd();
					if (val == '\'' || val == '"') {  // SysEng
						sco.skip_syseng_string(encoding.get(), val);
					} else {
						while (val != ':')
							val = sco.getd();
					}
				} else if (cmd == 'N') {
					cali();
					cali();
				} else if (cmd == 'O') {
					cali();
					cali();
					cali();
				} else if (cmd == 'P') {
					sco.getd();
				} else if (cmd == 'Q') {
					sco.getd();
				} else if (cmd == 'R') {
				} else if (cmd == 'S') {
					sco.getd();
				} else if (cmd == 'T') {
					cali();
					cali();
					cali();
				} else if (cmd == 'U') {
					cali();
					cali();
				} else if (cmd == 'V') {
					sco.getd();
					cali();
				} else if (cmd == 'W') {
					cali();
					cali();
					cali();
				} else if (cmd == 'X') {
					sco.getd();
				} else if (cmd == 'Y') {
					cali();
					cali();
				} else if (cmd == 'Z') {
					cali();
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
};

class NACT_Rance4Option final : public NACT_Rance4 {
	Dri maps;
	std::vector<uint8_t> cells;
	std::vector<uint16_t> map_objects;
	CG sprites, background;
	bool map_visible = false;
	bool startup_revealed = false;
	bool message_drawn = false;
	bool message_frame_visible = false;
	int walking_wait = 5;

	// ADV.COM 6670: Y26 selects a message layout, not a font size.
	void set_message_layout(int mode) {
		Window& w = text_w[text_window - 1];
		switch (mode) {
		case 0: w.reset(103, 295, 631, 391, true, false); break;
		case 1: w.reset(8, 324, 631, 391, true, false); break;
		case 2: w.reset(8, 328, 631, 374, true, false); break;
		case 3: w.reset(103, 295, 551, 391, true, false); break;
		default: return;
		}
		// Keep the ADV.COM line pitch while using larger rendered glyphs.
		text_style.font_size = mode == 0 ? 22 : 20;
		text_style.line_space = 0;
		reset_text_pos(w.sx, w.sy);
		message_drawn = false;
	}

	void draw_message_frame() {
		const Window& w = text_w[text_window - 1];
		// ADV.COM C54 uses black, two white lines, black, white,
		// and four black inset lines.
		ags->draw_window(w.sx - 8, w.sy - 8, w.ex + 8, w.ey + 8, true, 15, 0);
		message_drawn = true;
		message_frame_visible = true;
	}

	void draw_text(std::string_view string, bool wait = false) override {
		if (!string.empty() && !defining_menu_item() && !message_drawn) {
			draw_message_frame();
		}
		NACT::draw_text(string, wait);
	}

	// ADV.COM 76AD uses the word at F000:++index and a PIT channel 0
	// sample. Startup (77FB) seeds the ROM index before programming
	// channel 0 in mode 0 with a count of FFFF.
	std::vector<uint8_t> random_bios;
	uint16_t random_rom_index = 0;
	uint64_t random_timer_start = 0;
	uint64_t random_timer_frequency = 0;
	uint32_t random_pit_hz = 2457600;

	void init_pc98_random() {
		const char* override_path = std::getenv("SYSTEM3KAI_PC98_BIOS");
		std::string bios_path;
		if (override_path) {
			if (!*override_path) return;
			bios_path = override_path;
		}
#ifdef SYSTEM3_LIBRETRO
		else if (!system3_libretro_engine::get_system_directory().empty()) {
			bios_path = system3_libretro_engine::get_system_directory() + "/np2kai/bios.rom";
		}
#endif
		if (bios_path.empty()) return;
		SDL_RWops* fp = SDL_RWFromFile(bios_path.c_str(), "rb");
		if (fp) {
			Sint64 size = SDL_RWsize(fp);
			if ((size == 0x18000 || size == 0x10000) &&
			    SDL_RWseek(fp, size - 0x10000, RW_SEEK_SET) >= 0) {
				random_bios.resize(0x10000);
				if (SDL_RWread(fp, random_bios.data(), 1, random_bios.size()) != random_bios.size())
					random_bios.clear();
			}
			SDL_RWclose(fp);
		}

		if (random_bios.empty()) {
			WARNING("Rance 4 option: could not read PC-98 BIOS for random generator");
			return;
		}

		const char* clock = std::getenv("SYSTEM3KAI_PC98_PIT_HZ");
		if (clock && std::string_view(clock) == "1996800")
			random_pit_hz = 1996800;
		random_timer_frequency = SDL_GetPerformanceFrequency();
		if (!random_timer_frequency) {
			random_bios.clear();
			return;
		}
		random_timer_start = SDL_GetPerformanceCounter();
		// DOS load segment and the pre-start PIT value are unavailable in
		// a native interpreter. Start with a host-time-derived ROM index.
		random_rom_index = static_cast<uint16_t>(random_timer_start);
		TRACE("PC98 random: ROM index %d, PIT %d Hz", random_rom_index, random_pit_hz);
	}

	uint16_t pc98_random(uint16_t bound) {
		if (!bound)
			return 0;
		if (random_bios.empty()) {
			if (!seed)
				seed = 1;
			return random(bound);
		}

		++random_rom_index;
		uint16_t next = static_cast<uint16_t>(random_rom_index + 1);
		uint16_t word = random_bios[random_rom_index] |
		                (static_cast<uint16_t>(random_bios[next]) << 8);
		uint64_t elapsed = SDL_GetPerformanceCounter() - random_timer_start;
		uint64_t seconds = elapsed / random_timer_frequency;
		uint64_t fraction = elapsed % random_timer_frequency;
		uint16_t ticks = static_cast<uint16_t>(
			(seconds & 0xffff) * random_pit_hz +
			fraction * random_pit_hz / random_timer_frequency);
		uint16_t timer = static_cast<uint16_t>(0xffff - ticks);
		// 16-bit ADD discards carry, followed by unsigned DIV; the
		// remainder is incremented. The first PIT read is overwritten
		// by the second in the original routine.
		uint16_t sum = static_cast<uint16_t>(timer + word);
		TRACE("PC98 random sample: index=%d timer=%d", random_rom_index, timer);
		return (sum % bound) + 1;
	}

	void exec_y(int cmd, int param) override {
		switch (cmd) {
		case 2:
			// ADV.COM 6168 clears variables 1 through 10, regardless
			// of the argument. Do not clear the scenario's other flags.
			std::fill(var + 1, var + 11, 0);
			break;
		case 4:
			RND = pc98_random(param);
			TRACE("RND -> %d (range %d)", RND, param);
			break;
		case 6:
			// ADV.COM 61FF: 1000 snapshots the scenario page cache;
			// other values load or restore cached pages. Sco loads pages
			// on demand and preserves its own execution position.
			break;
		case 16:
			// ADV.COM 64EA / 0B5F removes the saved selection outline.
			// Menu redraw/close already restores the underlying pixels.
			// The map sprite is independent of that outline.
			break;
		case 20:
			// ADV.COM 65B3 / 426F copies a 32 KiB block between
			// driver buffers. R4 option uses mode 0 before a full
			// screen clear and title load. The native renderer composes
			// directly to the screen and has no PC-98 driver buffer.
			if (param != 0)
				WARNING("Rance 4 option: unverified Y 20,%d", param);
			break;
		case 25:
			// ADV.COM 65E2 selects the right or bottom menu.
			if (param == 0)
				menu_w[menu_window - 1].reset(432, 32, 576, 292, true, true);
			else
				menu_w[menu_window - 1].reset(16, 342, 631, 391, false, true);
			break;
		case 26:
			set_message_layout(param);
			break;
		case 7:
			// ADV.COM 6248 defines three graphics clear rectangles.
			if (param == 0 || param == 1 || param == 2) {
				ags->box_fill(SCREEN_FRONT, 0, 0, param == 1 ? 447 : 639,
					param == 0 ? 399 : param == 1 ? 287 : 336, 0);
				if (param == 0) {
					map_visible = false;
					message_frame_visible = false;
							}
				message_drawn = false;
			}
			break;
		case 40:
			// ADV.COM 6860 and AGS_16.COM 53A-665: sixteen
			// palette steps, with either one or four retraces per step.
			if (param >= 0 && param <= 7) {
				bool white = param >= 4;
				bool hide = (param & 1) != 0;
				bool slow = param == 0 || param == 1 || param == 4 || param == 7;
				ags->set_fade_color(white);
				for (int i = 1; i <= 16 && !terminate; ++i) {
					ags->set_fade_level(std::min(15, hide ? i : 16 - i) * 17);
					sys_sleep(slow ? 72 : 18);
				}
			}
			break;
		case 32:
			cmd_k();
			break;
		default:
			NACT_Sys2::exec_y(cmd, param);
			break;
		}
	}
	int sprite_x = 0, sprite_y = 0, sprite_frame = -1;

	void draw_sprite(int frame, int x, int y) {
		sprite_x = x;
		sprite_y = y;
		sprite_frame = frame;
		SDL_Rect src = {frame % 4 * 64, frame / 4 * 64, 64, 64};
		ags->blit_cg(SCREEN_FRONT, sprites, &src, x, y);
	}

	void restore_message_area(int index) {
		const Window& w = text_w[index - 1];
		// PC-98 text VRAM overlays the full map. Restore the underlying
		// graphics, including the outside of the text frame and Push glyph.
		int top = std::max(0, w.sy - 8);
		SDL_Rect area = {0, top, 640, 400 - top};
		ags->blit_cg(SCREEN_FRONT, background, &area, 0, top);
		if (sprite_frame >= 0 && sprite_y + 64 > top)
			draw_sprite(sprite_frame, sprite_x, sprite_y);
	}

	void clear_text_window(int index, bool erase) override {
		if (erase) {
			if (map_visible && background) {
				restore_message_area(index);
				message_frame_visible = false;
			} else if (message_drawn || message_frame_visible) {
				const Window& w = text_w[index - 1];
				ags->draw_window(w.sx - 8, w.sy - 8, w.ex + 8, w.ey + 8, true, 15, 0);
				message_frame_visible = true;
			}
		}
		message_drawn = false;
		NACT::clear_text_window(index, false);
		reset_text_pos(text_w[index - 1].sx, text_w[index - 1].sy);
	}

public:
	NACT_Rance4Option(const Config& config, const GameId& id)
		: NACT_Rance4(config, id) {
		maps.open("AMAP.DAT");
		set_message_layout(0);
		init_pc98_random();
	}

	// ADV.COM 2FC9: D0 saves a screen rectangle, D1 restores it,
	// and D3 sets the destination for the next CG operation.
	CG saved_cg[10];
	SDL_Point saved_pos[10] = {};
	SDL_Point saved_size[10] = {};
	SDL_Point saved_native_pos[10] = {};
	int saved_page[10] = {};
	uint8 sf_direction = 0;

	void cmd_d() override {
		int operation = cali();
		int a = cali();
		int b = cali();
		TRACE("D %d,%d,%d:", operation, a, b);
		switch (operation) {
		case 0:
			if (b < 10) {
				// The CG supplies the rectangle dimensions. The pixels
				// saved by the driver come from the visible screen.
				if (saved_page[b] != a || !saved_size[b].x) {
					CG shape = ags->load_cg_surface(a, -1, CG_EXTRACT_CG);
					if (!shape) {
						saved_cg[b] = CG();
						saved_size[b] = {0, 0};
						break;
					}
					saved_page[b] = a;
					saved_size[b] = {shape.width(), shape.height()};
					saved_native_pos[b] = {shape.x, shape.y};
				}
				int x = ags->cg_dest ? ags->cg_dest->x : saved_native_pos[b].x;
				int y = ags->cg_dest ? ags->cg_dest->y : saved_native_pos[b].y;
				saved_cg[b] = CG();
				if (x < 0 || y < 0 || x >= 640 || y >= 400)
					break;
				int width = std::min(saved_size[b].x, 640 - x);
				int height = std::min(saved_size[b].y, 400 - y);
				saved_pos[b] = {x, y};
				saved_cg[b] = ags->save_rect(x, y, width, height);
			}
			break;
		case 1:
			if (b < 10 && saved_cg[b]) {
				ags->blit_cg(SCREEN_FRONT, saved_cg[b], nullptr,
				             saved_pos[b].x, saved_pos[b].y);
			}
			break;
		case 3:
			ags->cg_dest = SDL_Point{a & 0xfff8, b};
			break;
		default:
			WARNING("Rance 4 option: unsupported D %d,%d,%d", operation, a, b);
			break;
		}
	}

	void cmd_e() override {
		int mode = cali();
		int operation = cali();
		int x = cali(), y = cali(), tile = cali(), flags = cali();
		TRACE("E %d,%d,%d,%d,%d,%d:", mode, operation, x, y, tile, flags);
		// ADV.COM 4D76 / 4E4C restores the map graphics from its
		// backing buffer for E 4,1. Leave the text area intact.
		if (mode == 4 && operation == 1 && background) {
			SDL_Rect area = {0, 0, 640, 320};
			ags->blit_cg(SCREEN_FRONT, background, &area, 0, 0);
			sprite_frame = -1;
			return;
		}
		WARNING("Rance 4 option: unsupported E %d,%d,%d,%d,%d,%d", mode, operation, x, y, tile, flags);
	}

	void cmd_u() override {
		// A transparent CG can overwrite the message frame as well.
		NACT_Sys2::cmd_u();
		message_drawn = false;
	}

	void cmd_g() override {
		int page = cali();
		TRACE("G %d:", page);
		CG previous;
		bool reveal_title = page == 33 && !startup_revealed;
		if (reveal_title)
			previous = ags->save_rect(0, 0, 640, 400);
		load_cg(page, -1);
		if (reveal_title) {
			startup_revealed = true;
			CG next = ags->save_rect(0, 0, 640, 400);
			// Reveal the loaded image from left to right.
			for (int x = 0; x < 640 && !terminate; x += 16) {
				SDL_Rect remaining = {x + 16, 0, 640 - x - 16, 400};
				if (remaining.w > 0)
					ags->blit_cg(SCREEN_FRONT, previous, &remaining, remaining.x, 0);
				SDL_Rect strip = {x, 0, 16, 400};
				ags->blit_cg(SCREEN_FRONT, next, &strip, x, 0);
				sys_sleep(16);
			}
		}
		message_drawn = false;
		message_frame_visible = false;
		map_visible = page == 39 || page == 40;
		if (map_visible) {
			background = ags->save_rect(0, 0, 640, 400);
			sprite_frame = -1;
		}
	}

	void cmd_k() override {
		if (sco.page() == 4)
			TRACE("SF K waiting");
		// SF Rance advances by two coordinate units per direction.
		// Wait for release before accepting the same held direction again.
		if (sco.page() == 4 && sf_direction) {
			while (!terminate && (get_key() & 0x0f) == sf_direction)
				sys_sleep(16);
			sf_direction = 0;
		} else if (sco.page() != 4) {
			sf_direction = 0;
		}
		if (map_visible && background) {
			restore_message_area(text_window);
			message_drawn = false;
		}
		while (!terminate) {
			uint8 key = get_key() & 0x1f;
			// ADV.COM passes the full key mask to the scenario. Its
			// movement loop resolves diagonals and cancels opposite keys.
			if (key) {
				if (sco.page() == 4)
					sf_direction = key & 0x0f;
				var[1] = key;
				if (key == 0x10)
					wait_key_release(0x10);
				break;
			}
			sys_sleep(16);
		}
		TRACE("K -> %d", var[1]);
	}

	void select_map(int page) override {
		cells = (page == 1 || page == 2) ? maps.load(page) : std::vector<uint8_t>{};
		if (cells.size() < 12 * 8 * 2)
			sys_error("Cannot load AMAP.DAT page %d", page);
		map_objects.assign(12 * 8, 0xffff);
		background = ags->save_rect(0, 0, 640, 400);
		map_visible = true;
		sprite_frame = -1;
		if (!sprites) {
			sprites = ags->load_cg_surface(38, -1, CG_GET_PALETTE | CG_EXTRACT_PALETTE | CG_EXTRACT_CG);
			if (!sprites || sprites.width() < 256 || sprites.height() < 192)
				sys_error("Invalid option disk sprite sheet");
			sdl::SetSurfaceColorKey(sprites.surface(), true, surface_line(sprites.surface(), 0)[0]);
		}
	}

	void cmd_t() override {
		int x = cali();
		int y = cali();
		int tile = cali() & 0xff;
		// ADV.COM 438A: FE clears all overrides, FF clears one.
		if (map_objects.empty())
			map_objects.assign(12 * 8, 0xffff);
		if (tile == 0xfe)
			std::fill(map_objects.begin(), map_objects.end(), 0xffff);
		else if (x < 12 && y < 8)
			map_objects[y * 12 + x] = tile == 0xff ? 0xffff : tile;
		TRACE("T %d,%d,%d", x, y, tile);
	}

	void cmd_n() override {
		int x = cali();
		int y = cali();
		// Each cell contains an event number and two flags (solid, interactive).
		var[1] = var[3] = 0;
		var[2] = 1;
		// ADV.COM 488C indexes the dynamic layer first, then AMAP.
		if (!cells.empty() && x < 12 && y < 8) {
			int cell = 12 * y + x;
			if (!map_objects.empty() && map_objects[cell] != 0xffff) {
				var[1] = map_objects[cell];
				var[2] = var[3] = 1;
			} else {
				var[1] = cells[cell * 2];
				var[2] = cells[cell * 2 + 1] & 1;
				var[3] = (cells[cell * 2 + 1] >> 1) & 1;
			}
		}
		TRACE("N %d,%d -> %d,%d,%d", x, y, var[1], var[2], var[3]);
	}

	void cmd_o() override {
		int x = cali();
		int y = cali();
		int action = cali();
		// ADV.COM 43ED-441A changes the walking wait with O ...,32+n.
		if (action >= 0x20 && action < 0x30) {
			walking_wait = action - 0x20;
			return;
		}
		if (action >= 0x30 && action < 0x40)
			return;
		if (!background || x < 1 || x > 10 || y < 1 || y > 6)
			return;
		int dx = (x - 1) * 64, dy = (y - 1) * 64;
		// Restore the last drawn sprite, which may straddle two tiles.
		if (sprite_frame >= 0) {
			SDL_Rect previous = {sprite_x, sprite_y, 64, 64};
			ags->blit_cg(SCREEN_FRONT, background, &previous, sprite_x, sprite_y);
			sprite_frame = -1;
		}
		SDL_Rect tile = {dx, dy, 64, 64};
		ags->blit_cg(SCREEN_FRONT, background, &tile, dx, dy);
		if (action >= 0x40) {
			sprite_frame = -1;
			return;
		}
		int frame;
		switch (action & 15) {
		case 1: frame = 7; break;
		case 2: frame = 1; break;
		case 4: frame = 4; break;
		case 8: frame = 10; break;
		default: return;
		}
		// ADV.COM 445E maps directions to the middle walking frame.
		// 4550/4611/46D2/4793 move in four 16-pixel increments.
		if (action & 16) {
			draw_sprite(frame, dx, dy);
			return;
		}
		int step_x = 0, step_y = 0;
		switch (action & 15) {
		case 1: step_y = -16; break;
		case 2: step_y = 16; break;
		case 4: step_x = -16; break;
		case 8: step_x = 16; break;
		}
		int previous_x = dx, previous_y = dy;
		const int offsets[] = {-1, 0, 1, 0};
		// Distribute the movement time evenly over the four 16-pixel steps.
		const int total_ms = (walking_wait + std::max(0, walking_wait - 2) +
		                      std::max(0, walking_wait - 4)) * 45;
		const int step_ms = (total_ms + 3) / 4;
		for (int i = 0; i < 4 && !terminate; ++i) {
			if (i != 0) {
				SDL_Rect old = {previous_x, previous_y, 64, 64};
				ags->blit_cg(SCREEN_FRONT, background, &old, previous_x, previous_y);
				previous_x += step_x;
				previous_y += step_y;
			}
			int pose = frame + offsets[i];
			draw_sprite(pose, previous_x, previous_y);
			if (step_ms)
				sys_sleep(step_ms);
		}
		TRACE("O %d,%d,%d -> %d,%d", x, y, action, previous_x, previous_y);
	}
};

}  // namespace

// static
NACT* NACT::create_system2(const Config& config, const GameId& game_id)
{
	switch (game_id.game) {
	case GameId::RANCE3_HINT:
		return new NACT_Rance3Hint(config, game_id);
	case GameId::RANCE4_OPT:
		return new NACT_Rance4Option(config, game_id);
	case GameId::RANCE4:
		return new NACT_Rance4(config, game_id);
	default:
		return new NACT_Sys2(config, game_id);
	}
}
