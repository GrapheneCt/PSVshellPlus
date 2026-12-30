#include <kernel.h>
#include <libdbg.h>
#include <paf.h>

#include "global.h"
#include "utils.h"
#include "psvs.h"
#include "hud.h"
#include "tracker.h"

using namespace paf;

namespace psvs
{
	static psvs::Hud *s_currentHud = NULL;
	static int32_t s_casShift = -1;

	Hud *Hud::GetCurrentHud()
	{
		return s_currentHud;
	}

	void Hud::SetCasShift(int32_t shift)
	{
		s_casShift = shift;
	}

	Hud::Hud(BaseType type)
	{
		Plugin::TemplateOpenParam tmpParam;
		Plugin::PageOpenParam pgiParam;

		pgiParam.overwrite_draw_priority = 6;
		m_coreRoot = g_corePlugin->PageOpen("psvs_page_hud", pgiParam);

		switch (type) {
		case BaseType_Mini:
			g_corePlugin->TemplateOpen(m_coreRoot, psvs_template_hud_bg_mini, tmpParam);
			m_root = m_coreRoot->GetChild(m_coreRoot->GetChildrenNum() - 1);
			m_root->ShowAnim(common::transition::Type_FadeinFast);
			break;
		case BaseType_Full:
			g_corePlugin->TemplateOpen(m_coreRoot, psvs_template_hud_bg_full, tmpParam);
			m_root = m_coreRoot->GetChild(m_coreRoot->GetChildrenNum() - 1);
			m_root->ShowAnim(common::transition::Type_FadeinFast);
			break;
		case BaseType_Dev:
			g_corePlugin->TemplateOpen(m_coreRoot, psvs_template_hud_bg_dev, tmpParam);
			m_root = m_coreRoot->GetChild(m_coreRoot->GetChildrenNum() - 1);
			m_root->ShowAnim(common::transition::Type_FadeinFast);
			break;
		default:
			break;
		}

		psvsSetFpsCounterTarget(tracker::GetFpsCounterTarget());
	}

	Hud::~Hud()
	{
		Plugin::PageCloseParam pgcParam;

		psvsSetFpsCounterTarget(PSVS_FPS_COUNTER_TARGET_NONE);

		pgcParam.fade = true;
		g_corePlugin->PageClose("psvs_page_hud", pgcParam);

		s_currentHud = NULL;
	}

	HudMicro::HudMicro() : Hud::Hud(Hud::BaseType_None)
	{
		Plugin::TemplateOpenParam tmpParam;

		m_oldFps = 0;

		g_corePlugin->TemplateOpen(m_coreRoot, psvs_template_hud_micro, tmpParam);
		m_fps = (ui::Text *)m_coreRoot->FindChild(psvs_text_fps_micro);
		m_root = m_fps;
		common::MainThreadCallList::Register(Update, this);
		s_currentHud = this;
	}

	HudMicro::~HudMicro()
	{
		common::MainThreadCallList::Unregister(Update, this);
	}

	void HudMicro::SetPosition(Position pos)
	{
		math::v4 vec(0.0f);

		switch (pos) {
		case Position_UpLeft:
			vec.set_x(-920.0f);
			vec.set_y(-10.0f);
			break;
		case Position_UpRight:
			vec.set_x(-16.0f);
			vec.set_y(-10.0f);
			break;
		case Position_DownLeft:
			vec.set_x(-920.0f);
			vec.set_y(-520.0f);
			break;
		case Position_DownRight:
			vec.set_x(-16.0f);
			vec.set_y(-520.0f);
			break;
		}

		m_root->SetPos(vec);
	}

	void HudMicro::Update(void *arg)
	{
		wstring wtext;
		wchar_t wbuf[6];
		HudMicro *obj = (HudMicro *)arg;

		//Update FPS
		psvsSetFpsCounterTarget(tracker::GetFpsCounterTarget());
		int32_t fps = psvsGetFps();

		if (fps != obj->m_oldFps) {
			sce_paf_swprintf(wbuf, 6, L"%d", fps);
			wtext = wbuf;
			obj->m_fps->SetString(wtext);
		}

		obj->m_oldFps = fps;
	}

	HudMini::HudMini(Hud::BaseType type) : Hud::Hud(type)
	{
		Plugin::TemplateOpenParam tmpParam;

		m_oldFps = 0;

		g_corePlugin->TemplateOpen(m_root, psvs_template_hud_mini, tmpParam);

		m_cpuAvg[0] = (ui::Text *)m_root->FindChild(psvs_text_cpu_0);
		m_cpuAvg[1] = (ui::Text *)m_root->FindChild(psvs_text_cpu_1);
		m_cpuAvg[2] = (ui::Text *)m_root->FindChild(psvs_text_cpu_2);
		m_cpuAvg[3] = (ui::Text *)m_root->FindChild(psvs_text_cpu_3);
		m_cpuPeak = (ui::Text *)m_root->FindChild(psvs_text_cpu_peak);
		m_fps = (ui::Text *)m_root->FindChild(psvs_text_fps);

		common::MainThreadCallList::Register(Update, this);

		s_currentHud = this;
	}

	HudMini::~HudMini()
	{
		common::MainThreadCallList::Unregister(Update, this);
	}

	void HudMini::SetPosition(Position pos)
	{
		math::v4 vec(0.0f);

		switch (pos) {
		case Position_UpLeft:
			vec.set_x(10.0f);
			vec.set_y(-10.0f);
			break;
		case Position_UpRight:
			vec.set_x(600.0f);
			vec.set_y(-10.0f);
			break;
		case Position_DownLeft:
			vec.set_x(10.0f);
			vec.set_y(-470.0f);
			break;
		case Position_DownRight:
			vec.set_x(600.0f);
			vec.set_y(-470.0f);
			break;
		}

		m_root->SetPos(vec);
	}

	void HudMini::Update(void *arg)
	{
		wstring wtext;
		wchar_t wbuf[16];
		PSVSCpu cpu;
		HudMini *obj = (HudMini *)arg;

		//Update FPS
		psvsSetFpsCounterTarget(tracker::GetFpsCounterTarget());
		int32_t fps = psvsGetFps();

		if (fps != obj->m_oldFps) {
			sce_paf_swprintf(wbuf, 16, L" %d FPS", fps);
			wtext = wbuf;
			obj->m_fps->SetString(wtext);
			//obj->fps->SetColor(ui::Text::ColorType_Text, 1, 2, &ScaleColor(30 - fps, 0, 30));
		}

		obj->m_oldFps = fps;

		//Update CPU
		psvsGetCpu(&cpu);

		for (int i = 0; i < SCE_KERNEL_MAX_CPU; i++) {
			sce_paf_swprintf(wbuf, 16, L" %d%%", cpu.avg[i]);
			wtext = wbuf;
			obj->m_cpuAvg[i]->SetString(wtext);
			//obj->cpuAvg[i]->SetColor(ui::Text::ColorType_Text, 1, LengthOfValue(cpu.avg[i]), &ScaleColor(cpu.avg[i], 0, 100));
		}

		sce_paf_swprintf(wbuf, 16, L" %d%%", cpu.peak);
		wtext = wbuf;
		obj->m_cpuPeak->SetString(wtext);
		//obj->cpuPeak->SetColor(ui::Text::ColorType_Text, 1, LengthOfValue(cpu.peak), &ScaleColor(cpu.peak, 0, 100));
	}

	HudFull::HudFull() : HudMini::HudMini(Hud::BaseType_Full)
	{
		Plugin::TemplateOpenParam tmpParam;

		m_oldMem.mainTotal = __INT_MAX__;
		m_oldMem.cdramTotal = __INT_MAX__;
		m_oldMem.phycontTotal = __INT_MAX__;
		m_oldMem.cdialogTotal = __INT_MAX__;
		m_memTick = 0;

		g_corePlugin->TemplateOpen(m_root, psvs_template_hud_full, tmpParam);

		m_ramUsed = (ui::Text *)m_root->FindChild(psvs_text_ram_used);
		m_cdramUsed = (ui::Text *)m_root->FindChild(psvs_text_cdram_used);
		m_phyUsed = (ui::Text *)m_root->FindChild(psvs_text_phy_used);
		m_cdlgUsed = (ui::Text *)m_root->FindChild(psvs_text_cdlg_used);
		m_ramTotal = (ui::Text *)m_root->FindChild(psvs_text_ram_total);
		m_cdramTotal = (ui::Text *)m_root->FindChild(psvs_text_cdram_total);
		m_phyTotal = (ui::Text *)m_root->FindChild(psvs_text_phy_total);
		m_cdlgTotal = (ui::Text *)m_root->FindChild(psvs_text_cdlg_total);
		m_app = (ui::Text *)m_root->FindChild(psvs_text_app);

		common::MainThreadCallList::Register(Update, this);

		s_currentHud = this;
	}

	HudFull::~HudFull()
	{
		common::MainThreadCallList::Unregister(Update, this);
	}

	void HudFull::SetPosition(Position pos)
	{
		math::v4 vec(0.0f);

		switch (pos) {
		case Position_UpLeft:
			vec.set_x(10.0f);
			vec.set_y(-10.0f);
			break;
		case Position_UpRight:
			vec.set_x(600.0f);
			vec.set_y(-10.0f);
			break;
		case Position_DownLeft:
			vec.set_x(10.0f);
			vec.set_y(-334.0f);
			break;
		case Position_DownRight:
			vec.set_x(600.0f);
			vec.set_y(-334.0f);
			break;
		}

		m_root->SetPos(vec);
	}

	void HudFull::Update(void *arg)
	{
		wstring wtext;
		PSVSMem mem;
		uint32_t tickNow = sceKernelGetProcessTimeLow();
		HudFull *obj = (HudFull *)arg;

		if (tickNow - obj->m_memTick > PSVS_FULL_UPDATE_WINDOW_USEC) {
			//Update memory
			psvsGetMem(s_casShift, &mem);

			if (obj->m_oldMem.mainTotal != mem.mainTotal || obj->m_oldMem.mainFree != mem.mainFree)
				SetMemLabel(mem.mainTotal - mem.mainFree, mem.mainTotal, obj->m_ramUsed, obj->m_ramTotal);
			if (obj->m_oldMem.cdramTotal != mem.cdramTotal || obj->m_oldMem.cdramFree != mem.cdramFree)
				SetMemLabel(mem.cdramTotal - mem.cdramFree, mem.cdramTotal, obj->m_cdramUsed, obj->m_cdramTotal);
			if (obj->m_oldMem.phycontTotal != mem.phycontTotal || obj->m_oldMem.phycontFree != mem.phycontFree)
				SetMemLabel(mem.phycontTotal - mem.phycontFree, mem.phycontTotal, obj->m_phyUsed, obj->m_phyTotal);
			if (obj->m_oldMem.cdialogTotal != mem.cdialogTotal || obj->m_oldMem.cdialogFree != mem.cdialogFree)
				SetMemLabel(mem.cdialogTotal - mem.cdialogFree, mem.cdialogTotal, obj->m_cdlgUsed, obj->m_cdlgTotal);

			//Update fg app
			obj->m_app->SetString(*tracker::GetCurrentAppName());

			obj->m_memTick = tickNow;
			obj->m_oldMem = mem;
		}
	}

	void HudFull::SetMemLabel(uint32_t used, uint32_t total, paf::ui::Text *usedText, paf::ui::Text *totalText)
	{
		wstring wtext;
		wchar_t wbuf[32];
		math::v4 green(0.0f, 1.0f, 0.0f, 1.0f);

		int32_t usedValue = ValueFromSize(used);
		int32_t totalValue = ValueFromSize(total);

		sce_paf_swprintf(wbuf, 32, L" %d %ls /", usedValue, UnitsFromSize(used));
		wtext = wbuf;
		usedText->SetString(wtext);
		//usedText->SetColor(ui::Text::ColorType_Text, 1, LengthOfValue(usedValue), &ScaleColor(used, total - (total / 10), total + (total / 10)));

		sce_paf_swprintf(wbuf, 32, L" %d %ls", totalValue, UnitsFromSize(total));
		wtext = wbuf;
		totalText->SetString(wtext);
		//totalText->SetColor(ui::Text::ColorType_Text, 1, LengthOfValue(totalValue), &green);
	}

	HudDev::HudDev() : HudMini::HudMini(Hud::BaseType_Dev)
	{
		Plugin::TemplateOpenParam tmpParam;

		m_oldMem.mainTotal = __INT_MAX__;
		m_oldMem.cdramTotal = __INT_MAX__;
		m_oldMem.phycontTotal = __INT_MAX__;
		m_oldMem.cdialogTotal = __INT_MAX__;
		m_oldVnz.core0 = __INT_MAX__;
		m_oldVnz.core1 = __INT_MAX__;
		m_oldVnz.core2 = __INT_MAX__;
		m_oldVnz.core3 = __INT_MAX__;
		m_oldVnz.core4 = __INT_MAX__;
		m_oldVnz.core5 = __INT_MAX__;
		m_oldVnz.core6 = __INT_MAX__;
		m_oldVnz.core7 = __INT_MAX__;
		m_oldVnz.average = __INT_MAX__;
		m_oldVnz.peak = __INT_MAX__;
		m_vnzNeedUpdate = false;
		m_memTickCommon = 0;
		m_memTickVnzUpd = 0;
		m_memTickBat = 0;

		g_corePlugin->TemplateOpen(m_root, psvs_template_hud_dev, tmpParam);

		m_vnz[0] = (ui::Text *)m_root->FindChild(psvs_text_vnz_0);
		m_vnz[1] = (ui::Text *)m_root->FindChild(psvs_text_vnz_1);
		m_vnz[2] = (ui::Text *)m_root->FindChild(psvs_text_vnz_2);
		m_vnz[3] = (ui::Text *)m_root->FindChild(psvs_text_vnz_3);
		m_vnz[4] = (ui::Text *)m_root->FindChild(psvs_text_vnz_4);
		m_vnz[5] = (ui::Text *)m_root->FindChild(psvs_text_vnz_5);
		m_vnz[6] = (ui::Text *)m_root->FindChild(psvs_text_vnz_6);
		m_vnz[7] = (ui::Text *)m_root->FindChild(psvs_text_vnz_7);
		m_vnzPeak = (ui::Text *)m_root->FindChild(psvs_text_vnz_peak);
		m_batCur = (ui::Text *)m_root->FindChild(psvs_text_bat_cur);

		if (SCE_PAF_IS_DOLCE) {
			wstring wtext = L"DOLCE";
			m_batCur->SetString(wtext);
		}

		m_ramUsed = (ui::Text *)m_root->FindChild(HudFull::psvs_text_ram_used);
		m_cdramUsed = (ui::Text *)m_root->FindChild(HudFull::psvs_text_cdram_used);
		m_phyUsed = (ui::Text *)m_root->FindChild(HudFull::psvs_text_phy_used);
		m_cdlgUsed = (ui::Text *)m_root->FindChild(HudFull::psvs_text_cdlg_used);
		m_ramTotal = (ui::Text *)m_root->FindChild(HudFull::psvs_text_ram_total);
		m_cdramTotal = (ui::Text *)m_root->FindChild(HudFull::psvs_text_cdram_total);
		m_phyTotal = (ui::Text *)m_root->FindChild(HudFull::psvs_text_phy_total);
		m_cdlgTotal = (ui::Text *)m_root->FindChild(HudFull::psvs_text_cdlg_total);
		m_app = (ui::Text *)m_root->FindChild(HudFull::psvs_text_app);

		common::MainThreadCallList::Register(Update, this);

		s_currentHud = this;
	}

	HudDev::~HudDev()
	{
		common::MainThreadCallList::Unregister(Update, this);
	}

	void HudDev::SetPosition(Position pos)
	{
		math::v4 vec(0.0f);

		switch (pos) {
		case Position_UpLeft:
			vec.set_x(10.0f);
			vec.set_y(-10.0f);
			break;
		case Position_UpRight:
			vec.set_x(600.0f);
			vec.set_y(-10.0f);
			break;
		case Position_DownLeft:
			vec.set_x(10.0f);
			vec.set_y(-256.0f);
			break;
		case Position_DownRight:
			vec.set_x(600.0f);
			vec.set_y(-256.0f);
			break;
		}

		m_root->SetPos(vec);
	}

	void HudDev::Update(void *arg)
	{
		wstring wtext;
		wchar_t wbuf[16];
		PSVSMem mem;
		PSVSVenezia vnz;
		PSVSBattery bat;
		uint32_t tickNow = sceKernelGetProcessTimeLow();
		HudDev *obj = (HudDev *)arg;

		if (tickNow - obj->m_memTickVnzUpd > PSVS_VNZ_UPDATE_WINDOW_USEC) {
			//Update Venezia
			sceCodecEnginePmonStop();
			psvsGetVeneziaInfo(&vnz);
			sceCodecEnginePmonReset();
			sceCodecEnginePmonStart();
			obj->m_vnzNeedUpdate = true;
			obj->m_memTickVnzUpd = tickNow;
		}

		if (!SCE_PAF_IS_DOLCE && (tickNow - obj->m_memTickBat > PSVS_BAT_UPDATE_WINDOW_USEC)) {
			//Update battery
			psvsGetBatteryInfo(&bat);

			if (obj->m_oldBat.current != bat.current) {
				sce_paf_swprintf(wbuf, 16, L" %d mA", bat.current);
				wtext = wbuf;
				obj->m_batCur->SetString(wtext);
			}

			obj->m_memTickBat = tickNow;
			obj->m_oldBat = bat;
		}

		if (tickNow - obj->m_memTickCommon > PSVS_FULL_UPDATE_WINDOW_USEC) {

			if (obj->m_vnzNeedUpdate) {
				if (obj->m_oldVnz.core0 != vnz.core0) {
					sce_paf_swprintf(wbuf, 16, L" %d%%", vnz.core0);
					wtext = wbuf;
					obj->m_vnz[0]->SetString(wtext);
				}
				if (obj->m_oldVnz.core1 != vnz.core1) {
					sce_paf_swprintf(wbuf, 16, L" %d%%", vnz.core1);
					wtext = wbuf;
					obj->m_vnz[1]->SetString(wtext);
				}
				if (obj->m_oldVnz.core2 != vnz.core2) {
					sce_paf_swprintf(wbuf, 16, L" %d%%", vnz.core2);
					wtext = wbuf;
					obj->m_vnz[2]->SetString(wtext);
				}
				if (obj->m_oldVnz.core3 != vnz.core3) {
					sce_paf_swprintf(wbuf, 16, L" %d%%", vnz.core3);
					wtext = wbuf;
					obj->m_vnz[3]->SetString(wtext);
				}
				if (obj->m_oldVnz.core4 != vnz.core4) {
					sce_paf_swprintf(wbuf, 16, L" %d%%", vnz.core4);
					wtext = wbuf;
					obj->m_vnz[4]->SetString(wtext);
				}
				if (obj->m_oldVnz.core5 != vnz.core5) {
					sce_paf_swprintf(wbuf, 16, L" %d%%", vnz.core5);
					wtext = wbuf;
					obj->m_vnz[5]->SetString(wtext);
				}
				if (obj->m_oldVnz.core6 != vnz.core6) {
					sce_paf_swprintf(wbuf, 16, L" %d%%", vnz.core6);
					wtext = wbuf;
					obj->m_vnz[6]->SetString(wtext);
				}
				if (obj->m_oldVnz.core7 != vnz.core7) {
					sce_paf_swprintf(wbuf, 16, L" %d%%", vnz.core7);
					wtext = wbuf;
					obj->m_vnz[7]->SetString(wtext);
				}
				if (obj->m_oldVnz.peak != vnz.peak) {
					sce_paf_swprintf(wbuf, 16, L" %d%%", vnz.peak);
					wtext = wbuf;
					obj->m_vnzPeak->SetString(wtext);
				}
				obj->m_vnzNeedUpdate = SCE_FALSE;
			}

			//Update memory
			psvsGetMem(s_casShift, &mem);

			if (obj->m_oldMem.mainTotal != mem.mainTotal || obj->m_oldMem.mainFree != mem.mainFree)
				SetMemLabel(mem.mainTotal - mem.mainFree, mem.mainTotal, obj->m_ramUsed, obj->m_ramTotal);
			if (obj->m_oldMem.cdramTotal != mem.cdramTotal || obj->m_oldMem.cdramFree != mem.cdramFree)
				SetMemLabel(mem.cdramTotal - mem.cdramFree, mem.cdramTotal, obj->m_cdramUsed, obj->m_cdramTotal);
			if (obj->m_oldMem.phycontTotal != mem.phycontTotal || obj->m_oldMem.phycontFree != mem.phycontFree)
				SetMemLabel(mem.phycontTotal - mem.phycontFree, mem.phycontTotal, obj->m_phyUsed, obj->m_phyTotal);
			if (obj->m_oldMem.cdialogTotal != mem.cdialogTotal || obj->m_oldMem.cdialogFree != mem.cdialogFree)
				SetMemLabel(mem.cdialogTotal - mem.cdialogFree, mem.cdialogTotal, obj->m_cdlgUsed, obj->m_cdlgTotal);

			//Update fg app
			obj->m_app->SetString(*tracker::GetCurrentAppName());

			obj->m_memTickCommon = tickNow;
			obj->m_oldMem = mem;
			obj->m_oldVnz = vnz;
		}
	}

	void HudDev::SetMemLabel(uint32_t used, uint32_t total, paf::ui::Text *usedText, paf::ui::Text *totalText)
	{
		wstring wtext;
		wchar_t wbuf[32];
		math::v4 green(0.0f, 1.0f, 0.0f, 1.0f);

		int32_t usedValue = ValueFromSize(used);
		int32_t totalValue = ValueFromSize(total);

		sce_paf_swprintf(wbuf, 32, L" %d %ls /", usedValue, UnitsFromSize(used));
		wtext = wbuf;
		usedText->SetString(wtext);
		//usedText->SetColor(ui::Text::ColorType_Text, 1, LengthOfValue(usedValue), &ScaleColor(used, total - (total / 10), total + (total / 10)));

		sce_paf_swprintf(wbuf, 32, L" %d %ls", totalValue, UnitsFromSize(total));
		wtext = wbuf;
		totalText->SetString(wtext);
		//totalText->SetColor(ui::Text::ColorType_Text, 1, LengthOfValue(totalValue), &green);
	}
}