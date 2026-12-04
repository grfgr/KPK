// The «KPK Admin» window of the VPPAdminTools panel: everything the admin KPK «Куратор» did.
// Button: VPP permission MenuKPKAdmin; the server checks KPK:Admin for every command.
modded class VPPAdminHud
{
	override void DefineButtons()
	{
		super.DefineButtons();
		InsertButton("MenuKPKAdmin", "KPK Admin", "KPK/data/kpk_vpp_icon_ca.paa", "КПК: игроки и их КПК, группировки, задания");
	}
};

class MenuKPKAdmin extends AdminHudSubMenu
{
	protected static const string DIR = "KPK/gui/layouts/";
	protected static const int TAB_PLAYERS = 0;
	protected static const int TAB_FACTIONS = 1;
	protected static const int TAB_TASKS = 2;

	protected bool m_Init;
	protected Widget m_Content;
	protected int m_Tab;
	protected ref array<Widget> m_TabPlayers = new array<Widget>();
	protected ref array<Widget> m_TabFactions = new array<Widget>();
	protected ref array<Widget> m_TabTasks = new array<Widget>();
	protected ButtonWidget m_TabBtnPlayers;
	protected ButtonWidget m_TabBtnFactions;
	protected ButtonWidget m_TabBtnTasks;
	protected TextWidget m_Status;
	protected float m_RefreshIn;
	protected int m_Built = -1;              // the tab whose widgets exist (the engine caps widgets of all mods together)
	protected bool m_WasShown;

	// players
	protected TextListboxWidget m_PlayerList;
	protected ButtonWidget m_BtnInspect;
	protected ButtonWidget m_BtnInspectOff;
	protected MultilineTextWidget m_InspectText;

	// factions
	protected TextListboxWidget m_FactionList;
	protected TextListboxWidget m_MemberList;
	protected MultilineTextWidget m_FactionInfo;
	protected EditBoxWidget m_EdNewFaction;
	protected ButtonWidget m_BtnCreateFaction;
	protected ButtonWidget m_BtnEncDesc;
	protected ButtonWidget m_BtnEncLeader;
	protected ButtonWidget m_BtnEncMembers;
	protected ButtonWidget m_BtnEncLoc;
	protected ButtonWidget m_BtnHidden;
	protected ButtonWidget m_BtnMates;
	protected ButtonWidget m_BtnColor;
	protected ButtonWidget m_BtnRemoveFaction;
	protected EditBoxWidget m_EdDesc;
	protected ButtonWidget m_BtnSaveDesc;
	protected EditBoxWidget m_EdLoc;
	protected ButtonWidget m_BtnSaveLoc;
	protected ButtonWidget m_BtnLocMe;
	protected ButtonWidget m_BtnLocClear;
	protected EditBoxWidget m_EdMember;
	protected ButtonWidget m_BtnEnroll;
	protected ButtonWidget m_BtnRoleMember;
	protected ButtonWidget m_BtnRoleDeputy;
	protected ButtonWidget m_BtnRoleLeader;
	protected ButtonWidget m_BtnKick;
	protected string m_FactionSel = "";      // selected faction id
	protected string m_RemoveArm = "";
	protected int m_LastFactionRow = -2;
	protected int m_LastMemberRow = -2;

	// tasks
	protected TextListboxWidget m_TaskList;
	protected MultilineTextWidget m_TaskInfo;
	protected ButtonWidget m_BtnTaskDone;
	protected ButtonWidget m_BtnTaskFail;
	protected ButtonWidget m_BtnTaskActive;
	protected ButtonWidget m_BtnTaskDelete;
	protected EditBoxWidget m_EdTaskTitle;
	protected EditBoxWidget m_EdTaskDesc;
	protected EditBoxWidget m_EdTaskReward;
	protected ButtonWidget m_BtnTaskTarget;
	protected ButtonWidget m_BtnTaskCreate;
	protected int m_TaskTarget = -1;          // -1 = for everybody, else index in the factions
	protected string m_TaskDelArm = "";
	protected int m_LastTaskRow = -2;

	void MenuKPKAdmin()
	{
		KPK_Client.s_OnVppData.Insert(OnData);
		KPK_Client.s_OnVppMsg.Insert(OnMsg);
	}

	void ~MenuKPKAdmin()
	{
		KPK_Client.s_OnVppData.Remove(OnData);
		KPK_Client.s_OnVppMsg.Remove(OnMsg);
	}

	override void OnCreate(Widget RootW)
	{
		super.OnCreate(RootW);
		M_SUB_WIDGET = CreateWidgets(DIR + "kpkvpp_window.layout");
		if (!M_SUB_WIDGET)
		{
			Print("[KPK] !!! KPK Admin: the window was not created (too many widgets of all mods together?)");
			return;
		}
		M_SUB_WIDGET.SetHandler(this);
		m_TitlePanel = M_SUB_WIDGET.FindAnyWidget("Header");
		m_closeButton = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnClose"));
		m_Content = M_SUB_WIDGET.FindAnyWidget("Content");
		// one cursor bar and one measuring text shared by all the text fields of the window
		if (m_Content)
		{
			Widget sharedCaret = GetGame().GetWorkspace().CreateWidgets(DIR + "kpkvpp_caret.layout", m_Content);
			TextWidget sharedMeasure = TextWidget.Cast(GetGame().GetWorkspace().CreateWidgets(DIR + "kpkvpp_measure.layout", m_Content));
			KPKVppTextBox.SetShared(sharedCaret, sharedMeasure);
		}
		m_TabBtnPlayers = MkButton(-1, "Игроки", 0.0, 0.0, 0.15, 0.05);
		m_TabBtnFactions = MkButton(-1, "Группировки", 0.155, 0.0, 0.15, 0.05);
		m_TabBtnTasks = MkButton(-1, "Задания", 0.31, 0.0, 0.15, 0.05);
		m_Status = MkLabel(-1, "", 0.47, 0.0, 0.53, 0.05);
		if (m_Status)
			m_Status.SetColor(ARGB(255, 233, 163, 61));

		m_Init = true;
		ShowTab(TAB_PLAYERS);
		Print("[KPK] KPK Admin window ready (v2: tabs built on demand)");
	}

	// ---------------------------------------------------------------- widget helpers (tab -1 = always shown)

	// a thin rim behind a map: ONE panel a little bigger than the block (the engine caps how many widgets all
	// mods together may create, a 5-widget frame per block ate that up)
	protected void Box(int tab, float x, float y, float w, float h)
	{
		if (!m_Content)
			return;
		Widget b = GetGame().GetWorkspace().CreateWidgets(DIR + "kpkvpp_box.layout", m_Content);
		if (!b)
			return;
		b.SetPos(x - 0.002, y - 0.003);
		b.SetSize(w + 0.004, h + 0.006);
		if (tab >= 0)
			TabWidgets(tab).Insert(b);
	}

	protected Widget Make(int tab, string file, float x, float y, float w, float h)
	{
		Widget wd = GetGame().GetWorkspace().CreateWidgets(DIR + file, m_Content);
		if (!wd)
			return null;
		wd.SetPos(x, y);
		wd.SetSize(w, h);
		if (tab >= 0)
			TabWidgets(tab).Insert(wd);
		return wd;
	}

	protected TextWidget MkLabel(int tab, string text, float x, float y, float w, float h)
	{
		TextWidget t = TextWidget.Cast(Make(tab, "kpkvpp_label.layout", x, y, w, h));
		if (t)
			t.SetText(text);
		return t;
	}

	protected MultilineTextWidget MkText(int tab, float x, float y, float w, float h)
	{
		return MultilineTextWidget.Cast(Make(tab, "kpkvpp_mtext.layout", x, y, w, h));
	}

	protected EditBoxWidget MkEdit(int tab, float x, float y, float w, float h)
	{
		return EditBoxWidget.Cast(Make(tab, "kpkvpp_edit.layout", x, y, w, h));
	}

	// fields for long text: the text is broken into lines inside the box, the mouse wheel scrolls it
	protected ref array<ref KPKVppTextBox> m_Boxes = new array<ref KPKVppTextBox>();
	protected ref array<int> m_BoxTabs = new array<int>();

	protected EditBoxWidget MkLongEdit(int tab, float x, float y, float w, float h)
	{
		Widget root = Make(tab, "kpkvpp_tbox.layout", x, y, w, h);
		if (!root)
			return MkEdit(tab, x, y, w, h);
		KPKVppTextBox box = new KPKVppTextBox(root);
		if (!box.m_Input)
			return null;
		m_Boxes.Insert(box);
		m_BoxTabs.Insert(tab);
		return box.m_Input;
	}

	override bool OnMouseWheel(Widget w, int x, int y, int wheel)
	{
		foreach (KPKVppTextBox box : m_Boxes)
		{
			if (!box.Owns(w))
				continue;
			if (wheel > 0)
				box.Scroll(-1);
			else
				box.Scroll(1);
			return true;
		}
		return super.OnMouseWheel(w, x, y, wheel);
	}

	protected ButtonWidget MkButton(int tab, string text, float x, float y, float w, float h)
	{
		ButtonWidget b = ButtonWidget.Cast(Make(tab, "kpkvpp_button.layout", x, y, w, h));
		SetText(b, text);
		return b;
	}

	// the lists live in kpkvpp_window.layout itself (the separate kpkvpp_list.layout went missing in some builds)
	protected TextListboxWidget MkList(int tab, string name, float x, float y, float w, float h)
	{
		TextListboxWidget list = null;
		if (m_Content)
			list = TextListboxWidget.Cast(m_Content.FindAnyWidget(name));
		if (!list)
			return TextListboxWidget.Cast(Make(tab, "kpkvpp_list.layout", x, y, w, h));

		list.SetPos(x, y);
		list.SetSize(w, h);
		list.Show(true);
		if (tab >= 0)
			TabWidgets(tab).Insert(list);
		return list;
	}

	protected void SetText(ButtonWidget b, string text)
	{
		if (!b)
			return;
		TextWidget t = TextWidget.Cast(b.FindAnyWidget("Label"));
		if (t)
			t.SetText(text);
	}

	protected string Val(EditBoxWidget e)
	{
		if (!e)
			return "";
		string t = e.GetText();
		return t.Trim();
	}

	protected array<Widget> TabWidgets(int tab)
	{
		if (tab == TAB_FACTIONS)
			return m_TabFactions;
		if (tab == TAB_TASKS)
			return m_TabTasks;
		return m_TabPlayers;
	}

	protected bool IsList(Widget w)
	{
		return TextListboxWidget.Cast(w) != null;
	}

	// only the open tab has widgets: switching destroys the old tab and builds the new one
	protected void ShowTab(int tab)
	{
		m_Tab = tab;
		if (!m_Init)
			return;
		if (m_Built != tab)
		{
			DestroyTab(m_Built);
			m_Built = tab;
			if (tab == TAB_FACTIONS)
				BuildFactions();
			else if (tab == TAB_TASKS)
				BuildTasks();
			else
				BuildPlayers();
		}
		m_LastFactionRow = -2;
		m_LastMemberRow = -2;
		m_LastTaskRow = -2;
		bool listsOk = true;
		if (tab == TAB_PLAYERS && !m_PlayerList)
			listsOk = false;
		if (tab == TAB_FACTIONS && (!m_FactionList || !m_MemberList))
			listsOk = false;
		if (tab == TAB_TASKS && !m_TaskList)
			listsOk = false;
		if (!listsOk)
		{
			Print("[KPK] !!! KPK Admin: list widgets not created (tab " + tab + ")");
			if (m_Status)
				m_Status.SetText("Ошибка: список не создан (слишком много элементов интерфейса?)");
		}
		OnData();
	}

	protected void DestroyTab(int tab)
	{
		if (tab < 0)
			return;
		if (KPKVppTextBox.s_Caret)
			KPKVppTextBox.s_Caret.Show(false);
		array<Widget> widgets = TabWidgets(tab);
		foreach (Widget gone : widgets)
		{
			if (!gone)
				continue;
			if (IsList(gone))
			{
				TextListboxWidget.Cast(gone).ClearItems();
				gone.Show(false);
			}
			else
				gone.Unlink();
		}
		widgets.Clear();
		for (int b = m_Boxes.Count() - 1; b >= 0; b--)
		{
			if (m_BoxTabs[b] == tab)
			{
				m_Boxes.Remove(b);
				m_BoxTabs.Remove(b);
			}
		}
		if (tab == TAB_PLAYERS)
		{
			m_PlayerList = null;
			m_BtnInspect = null;
			m_BtnInspectOff = null;
			m_InspectText = null;
		}
		else if (tab == TAB_FACTIONS)
		{
			m_FactionList = null;
			m_MemberList = null;
			m_FactionInfo = null;
			m_EdNewFaction = null;
			m_BtnCreateFaction = null;
			m_BtnEncDesc = null;
			m_BtnEncLeader = null;
			m_BtnEncMembers = null;
			m_BtnEncLoc = null;
			m_BtnHidden = null;
			m_BtnMates = null;
			m_BtnColor = null;
			m_BtnRemoveFaction = null;
			m_EdDesc = null;
			m_BtnSaveDesc = null;
			m_EdLoc = null;
			m_BtnSaveLoc = null;
			m_BtnLocMe = null;
			m_BtnLocClear = null;
			m_EdMember = null;
			m_BtnEnroll = null;
			m_BtnRoleMember = null;
			m_BtnRoleDeputy = null;
			m_BtnRoleLeader = null;
			m_BtnKick = null;
		}
		else if (tab == TAB_TASKS)
		{
			m_TaskList = null;
			m_TaskInfo = null;
			m_BtnTaskDone = null;
			m_BtnTaskFail = null;
			m_BtnTaskActive = null;
			m_BtnTaskDelete = null;
			m_EdTaskTitle = null;
			m_EdTaskDesc = null;
			m_EdTaskReward = null;
			m_BtnTaskTarget = null;
			m_BtnTaskCreate = null;
		}
		m_Built = -1;
	}

	// ---------------------------------------------------------------- build

	protected void BuildPlayers()
	{
		int T = TAB_PLAYERS;
		MkLabel(T, "Игроки (в сети сверху)", 0.0, 0.07, 0.4, 0.04);
		m_PlayerList = MkList(T, "ListPlayers", 0.0, 0.115, 0.4, 0.75);
		m_BtnInspect = MkButton(T, "Смотреть КПК", 0.0, 0.88, 0.195, 0.055);
		m_BtnInspectOff = MkButton(T, "Закрыть просмотр", 0.205, 0.88, 0.195, 0.055);
		MkLabel(T, "КПК игрока (только чтение)", 0.42, 0.07, 0.58, 0.04);
		m_InspectText = MkText(T, 0.42, 0.115, 0.58, 0.82);
	}

	protected void BuildFactions()
	{
		int T = TAB_FACTIONS;
		MkLabel(T, "Группировки", 0.0, 0.07, 0.3, 0.04);
		m_FactionList = MkList(T, "ListFactions", 0.0, 0.115, 0.3, 0.42);
		MkLabel(T, "Состав (выберите бойца)", 0.0, 0.55, 0.3, 0.04);
		m_MemberList = MkList(T, "ListMembers", 0.0, 0.595, 0.3, 0.34);

		float x = 0.32;
		m_FactionInfo = MkText(T, x, 0.07, 0.68, 0.17);

		float bw = 0.165;
		m_BtnEncDesc = MkButton(T, "", x, 0.25, bw, 0.05);
		m_BtnEncLeader = MkButton(T, "", x + (bw + 0.006), 0.25, bw, 0.05);
		m_BtnEncMembers = MkButton(T, "", x + (bw + 0.006) * 2, 0.25, bw, 0.05);
		m_BtnEncLoc = MkButton(T, "", x + (bw + 0.006) * 3, 0.25, bw, 0.05);
		m_BtnHidden = MkButton(T, "", x, 0.31, bw, 0.05);
		m_BtnMates = MkButton(T, "", x + (bw + 0.006), 0.31, bw, 0.05);
		m_BtnColor = MkButton(T, "Цвет >", x + (bw + 0.006) * 2, 0.31, bw, 0.05);
		m_BtnRemoveFaction = MkButton(T, "Удалить группировку", x + (bw + 0.006) * 3, 0.31, bw, 0.05);

		MkLabel(T, "Описание", x, 0.38, 0.12, 0.05);
		m_EdDesc = MkLongEdit(T, x + 0.12, 0.38, 0.4, 0.05);
		m_BtnSaveDesc = MkButton(T, "Сохранить", x + 0.53, 0.38, 0.15, 0.05);
		MkLabel(T, "Местоположение", x, 0.44, 0.12, 0.05);
		m_EdLoc = MkLongEdit(T, x + 0.12, 0.44, 0.4, 0.05);
		m_BtnSaveLoc = MkButton(T, "Сохранить", x + 0.53, 0.44, 0.15, 0.05);
		m_BtnLocMe = MkButton(T, "Точка = где я стою", x + 0.12, 0.5, 0.2, 0.05);
		m_BtnLocClear = MkButton(T, "Убрать с карты", x + 0.33, 0.5, 0.19, 0.05);

		MkLabel(T, "Позывной / Steam64", x, 0.59, 0.12, 0.05);
		m_EdMember = MkLongEdit(T, x + 0.12, 0.59, 0.4, 0.05);
		m_BtnEnroll = MkButton(T, "Зачислить", x + 0.53, 0.59, 0.15, 0.05);
		m_BtnRoleMember = MkButton(T, "В бойцы", x + 0.12, 0.65, 0.13, 0.05);
		m_BtnRoleDeputy = MkButton(T, "В замы", x + 0.255, 0.65, 0.13, 0.05);
		m_BtnRoleLeader = MkButton(T, "В лидеры", x + 0.39, 0.65, 0.13, 0.05);
		m_BtnKick = MkButton(T, "Исключить", x + 0.53, 0.65, 0.15, 0.05);

		MkLabel(T, "Новая группировка", x, 0.75, 0.12, 0.05);
		m_EdNewFaction = MkLongEdit(T, x + 0.12, 0.75, 0.4, 0.05);
		m_BtnCreateFaction = MkButton(T, "Создать", x + 0.53, 0.75, 0.15, 0.05);
	}

	protected void BuildTasks()
	{
		int T = TAB_TASKS;
		MkLabel(T, "Задания: для всех, группировок и групп", 0.0, 0.07, 0.55, 0.04);
		m_TaskList = MkList(T, "ListTasks", 0.0, 0.115, 0.55, 0.58);
		m_TaskInfo = MkText(T, 0.0, 0.71, 0.55, 0.16);
		m_BtnTaskDone = MkButton(T, "Выполнено", 0.0, 0.885, 0.13, 0.055);
		m_BtnTaskFail = MkButton(T, "Провалено", 0.14, 0.885, 0.13, 0.055);
		m_BtnTaskActive = MkButton(T, "Активно", 0.28, 0.885, 0.13, 0.055);
		m_BtnTaskDelete = MkButton(T, "Удалить", 0.42, 0.885, 0.13, 0.055);

		float x = 0.58;
		MkLabel(T, "Новое задание", x, 0.07, 0.42, 0.04);
		MkLabel(T, "Название", x, 0.12, 0.12, 0.05);
		m_EdTaskTitle = MkLongEdit(T, x + 0.12, 0.12, 0.3, 0.05);
		MkLabel(T, "Описание", x, 0.18, 0.12, 0.05);
		m_EdTaskDesc = MkLongEdit(T, x + 0.12, 0.18, 0.3, 0.05);
		MkLabel(T, "Награда", x, 0.24, 0.12, 0.05);
		m_EdTaskReward = MkLongEdit(T, x + 0.12, 0.24, 0.3, 0.05);
		MkLabel(T, "Кому", x, 0.3, 0.12, 0.05);
		m_BtnTaskTarget = MkButton(T, "", x + 0.12, 0.3, 0.3, 0.05);
		m_BtnTaskCreate = MkButton(T, "Выдать задание", x + 0.12, 0.37, 0.3, 0.055);
		MultilineTextWidget hint = MkText(T, x, 0.45, 0.42, 0.3);
		if (hint)
			hint.SetText("«Кому» переключает: всем игрокам или одной группировке. Задание для всех появляется у каждого как обычное, без заказчика. Задание группировке — как её собственное.");
	}

	// ---------------------------------------------------------------- data

	override void ShowSubMenu()
	{
		super.ShowSubMenu();
		m_RefreshIn = 0;
	}

	protected void Request()
	{
		KPK_Client.Send(KPK_C.VPP_REQUEST);
	}

	protected void Cmd(int action, KPK_Req req)
	{
		KPK_Client.Send(action, req);
	}


	// ---- moving the window by its header (own dragging: the engine's drag left a ghost of the header)
	protected bool m_WinDrag;
	protected bool m_WinMouseWas;
	protected int m_WinDragX;
	protected int m_WinDragY;
	protected float m_WinStartX;
	protected float m_WinStartY;

	protected void UpdateWindowDrag()
	{
		if (!M_SUB_WIDGET || !m_TitlePanel)
			return;
		bool down = (GetMouseState(MouseState.LEFT) & MB_PRESSED_MASK) != 0;
		int mx;
		int my;
		GetMousePos(mx, my);
		if (down && !m_WinMouseWas)
		{
			float hx;
			float hy;
			float hw;
			float hh;
			m_TitlePanel.GetScreenPos(hx, hy);
			m_TitlePanel.GetScreenSize(hw, hh);
			// the close button at the right end is not a handle
			if (mx >= hx && mx <= hx + hw - 40 && my >= hy && my <= hy + hh)
			{
				m_WinDrag = true;
				m_WinDragX = mx;
				m_WinDragY = my;
				M_SUB_WIDGET.GetPos(m_WinStartX, m_WinStartY);
			}
		}
		if (!down)
			m_WinDrag = false;
		if (m_WinDrag)
			M_SUB_WIDGET.SetPos(m_WinStartX + mx - m_WinDragX, m_WinStartY + my - m_WinDragY);
		m_WinMouseWas = down;
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		if (!m_Init)
			return;
		bool shown = IsSubMenuVisible();
		// a hidden window gives its widgets back (other mods' windows need them), an opened one builds its tab again
		if (!shown)
		{
			if (m_WasShown)
				DestroyTab(m_Built);
			m_WasShown = false;
			return;
		}
		if (!m_WasShown)
		{
			m_WasShown = true;
			ShowTab(m_Tab);
		}
		UpdateWindowDrag();
		foreach (KPKVppTextBox syncBox : m_Boxes)
			syncBox.Sync();
		m_RefreshIn -= timeslice;
		if (m_RefreshIn <= 0)
		{
			m_RefreshIn = 8;
			Request();
		}
		// list selections (checked every frame)
		int fr = -2;
		if (m_FactionList)
			fr = m_FactionList.GetSelectedRow();
		if (m_FactionList && fr != m_LastFactionRow)
		{
			m_LastFactionRow = fr;
			KPK_VppFaction f = FactionAt(fr);
			if (f)
				m_FactionSel = f.Id;
			m_RemoveArm = "";
			FillFactionDetails(true);
		}
		int mr = -2;
		if (m_MemberList)
			mr = m_MemberList.GetSelectedRow();
		if (m_MemberList && mr != m_LastMemberRow)
		{
			m_LastMemberRow = mr;
			KPK_VppFaction mf = SelectedFaction();
			if (mf && mr >= 0 && mr < mf.Members.Count() && m_EdMember)
				m_EdMember.SetText(mf.Members[mr].Callsign);
		}
		int tr = -2;
		if (m_TaskList)
			tr = m_TaskList.GetSelectedRow();
		if (m_TaskList && tr != m_LastTaskRow)
		{
			m_LastTaskRow = tr;
			m_TaskDelArm = "";
			SetText(m_BtnTaskDelete, "Удалить");
			FillTaskInfo();
		}
	}

	protected void OnMsg(string text)
	{
		if (m_Status)
			m_Status.SetText(text);
	}

	protected void OnData()
	{
		if (!m_Init)
			return;
		if (m_PlayerList && m_InspectText)
			FillPlayers();
		if (m_FactionList && m_MemberList && m_FactionInfo)
		{
			FillFactions();
			FillFactionDetails(m_LastMemberRow == -2);
		}
		if (m_TaskList && m_TaskInfo)
		{
			FillTasks();
			RefreshTaskTarget();
		}
	}

	protected void FillPlayers()
	{
		KPK_VppAdminData d = KPK_Client.s_Vpp;
		int keep = m_PlayerList.GetSelectedRow();
		m_PlayerList.ClearItems();
		foreach (KPK_PlayerEntry p : d.Players)
		{
			string row = p.Callsign;
			if (p.Faction != "")
				row += "  ·  " + p.Faction;
			if (p.Admin)
				row += "  ·  админ";
			if (!p.Online)
				row += "  ·  не в сети";
			int r = m_PlayerList.AddItem(row, null, 0);
			if (!p.Online)
				m_PlayerList.SetItemColor(r, 0, ARGB(255, 140, 140, 150));
			else if (p.Admin)
				m_PlayerList.SetItemColor(r, 0, ARGB(255, 240, 160, 70));
		}
		if (keep >= 0 && keep < m_PlayerList.GetNumItems())
			m_PlayerList.SelectRow(keep);
		if (d.Inspect != "")
			m_InspectText.SetText("ПРОСМОТР: " + d.Inspect + "\n\n" + d.InspectText);
		else
			m_InspectText.SetText("Выберите игрока и нажмите «Смотреть КПК»: его заметки, задания, метки и контакты.");
	}

	protected KPK_VppFaction FactionAt(int row)
	{
		KPK_VppAdminData d = KPK_Client.s_Vpp;
		if (row < 0 || row >= d.Factions.Count())
			return null;
		return d.Factions[row];
	}

	protected KPK_VppFaction SelectedFaction()
	{
		foreach (KPK_VppFaction f : KPK_Client.s_Vpp.Factions)
		{
			if (f.Id == m_FactionSel)
				return f;
		}
		return null;
	}

	protected void FillFactions()
	{
		m_FactionList.ClearItems();
		int sel = -1;
		array<ref KPK_VppFaction> list = KPK_Client.s_Vpp.Factions;
		for (int i = 0; i < list.Count(); i++)
		{
			KPK_VppFaction f = list[i];
			string row = f.Name + "  (" + f.Members.Count() + ")";
			if (f.Hidden)
				row += "  · скрыта";
			int r = m_FactionList.AddItem(row, null, 0);
			m_FactionList.SetItemColor(r, 0, f.Color);
			if (f.Id == m_FactionSel)
				sel = i;
		}
		if (sel >= 0)
			m_FactionList.SelectRow(sel);
		m_LastFactionRow = m_FactionList.GetSelectedRow();
	}

	protected string Toggle(string name, bool on, string onText, string offText)
	{
		if (on)
			return name + ": " + onText;
		return name + ": " + offText;
	}

	// fields: only when another faction is picked (typing is not overwritten by the refresh)
	protected void FillFactionDetails(bool fields)
	{
		if (!m_MemberList || !m_FactionInfo)
			return;
		KPK_VppFaction f = SelectedFaction();
		m_MemberList.ClearItems();
		if (!f)
		{
			m_FactionInfo.SetText("Выберите группировку в списке или создайте новую внизу.");
			SetText(m_BtnEncDesc, "Описание: —");
			SetText(m_BtnEncLeader, "Лидер: —");
			SetText(m_BtnEncMembers, "Состав: —");
			SetText(m_BtnEncLoc, "Место: —");
			SetText(m_BtnHidden, "Видна: —");
			SetText(m_BtnMates, "Метки: —");
			return;
		}
		string info = f.Name + "\nЛидер: " + f.Leader + "    численность: " + f.Members.Count();
		info += "\nМесто: " + f.Location;
		if (f.HasLocationPos)
			info += "  (на карте: " + Math.Round(f.LocX) + ", " + Math.Round(f.LocZ) + ")";
		info += "\n" + f.Description;
		m_FactionInfo.SetText(info);

		SetText(m_BtnEncDesc, Toggle("Описание", f.EncDescription, "шифр", "открыто"));
		SetText(m_BtnEncLeader, Toggle("Лидер", f.EncLeader, "шифр", "открыто"));
		SetText(m_BtnEncMembers, Toggle("Состав", f.EncMembers, "шифр", "открыто"));
		SetText(m_BtnEncLoc, Toggle("Место", f.EncLocation, "шифр", "открыто"));
		SetText(m_BtnHidden, Toggle("Видна", !f.Hidden, "да", "нет"));
		SetText(m_BtnMates, Toggle("Метки в мире", f.Mates, "вкл", "выкл"));
		if (m_RemoveArm == f.Id)
			SetText(m_BtnRemoveFaction, "Точно удалить?");
		else
			SetText(m_BtnRemoveFaction, "Удалить группировку");

		foreach (KPK_FactionMemberView m : f.Members)
		{
			string row = m.Callsign + "  ·  " + KPK_Const.RoleName(m.Role);
			if (!m.Online)
				row += "  ·  не в сети";
			int r = m_MemberList.AddItem(row, null, 0);
			if (m.Role == KPK_Role.LEADER)
				m_MemberList.SetItemColor(r, 0, ARGB(255, 240, 160, 70));
		}
		m_LastMemberRow = m_MemberList.GetSelectedRow();
		if (fields && m_EdDesc && m_EdLoc)
		{
			m_EdDesc.SetText(f.Description);
			m_EdLoc.SetText(f.Location);
		}
	}

	protected string StatusName(int s)
	{
		if (s == 1)
			return "выполнено";
		if (s == 2)
			return "провалено";
		return "активно";
	}

	protected KPK_VppTask SelectedTask()
	{
		if (!m_TaskList)
			return null;
		int r = m_TaskList.GetSelectedRow();
		array<ref KPK_VppTask> list = KPK_Client.s_Vpp.Tasks;
		if (r < 0 || r >= list.Count())
			return null;
		return list[r];
	}

	protected void FillTasks()
	{
		int keep = m_TaskList.GetSelectedRow();
		m_TaskList.ClearItems();
		foreach (KPK_VppTask t : KPK_Client.s_Vpp.Tasks)
		{
			int r = m_TaskList.AddItem(t.Title + "  ·  " + t.Where + "  ·  " + StatusName(t.Status), null, 0);
			if (t.Status == 1)
				m_TaskList.SetItemColor(r, 0, ARGB(255, 120, 200, 110));
			else if (t.Status == 2)
				m_TaskList.SetItemColor(r, 0, ARGB(255, 220, 90, 70));
		}
		if (keep >= 0 && keep < m_TaskList.GetNumItems())
			m_TaskList.SelectRow(keep);
		m_LastTaskRow = m_TaskList.GetSelectedRow();
		FillTaskInfo();
	}

	protected void FillTaskInfo()
	{
		if (!m_TaskInfo)
			return;
		KPK_VppTask t = SelectedTask();
		if (!t)
		{
			m_TaskInfo.SetText("Выберите задание в списке");
			return;
		}
		string info = t.Title + "  (" + t.Where + ", " + StatusName(t.Status) + ")";
		if (t.Author != "")
			info += "\nАвтор: " + t.Author;
		if (t.Reward != "")
			info += "\nНаграда: " + t.Reward;
		info += "\n" + t.Description;
		m_TaskInfo.SetText(info);
	}

	protected void RefreshTaskTarget()
	{
		array<ref KPK_VppFaction> list = KPK_Client.s_Vpp.Factions;
		if (m_TaskTarget >= list.Count())
			m_TaskTarget = -1;
		if (m_TaskTarget < 0)
			SetText(m_BtnTaskTarget, "всем игрокам");
		else
			SetText(m_BtnTaskTarget, "группировке «" + list[m_TaskTarget].Name + "»");
	}

	// ---------------------------------------------------------------- input

	protected void FactionOp(int op, string text = "", int arg = 0)
	{
		KPK_VppFaction f = SelectedFaction();
		if (!f && op != KPK_AdminOp.CREATE)
		{
			OnMsg("Выберите группировку");
			return;
		}
		KPK_Req req = new KPK_Req();
		req.I1 = op;
		req.I2 = arg;
		req.S2 = text;
		if (f)
			req.S1 = f.Id;
		Cmd(KPK_C.VPP_FACTION, req);
	}

	protected void TaskSet(int status, bool del)
	{
		KPK_VppTask t = SelectedTask();
		if (!t)
		{
			OnMsg("Выберите задание");
			return;
		}
		if (del && m_TaskDelArm != t.Id + t.Owner)
		{
			m_TaskDelArm = t.Id + t.Owner;
			SetText(m_BtnTaskDelete, "Точно удалить?");
			return;
		}
		m_TaskDelArm = "";
		SetText(m_BtnTaskDelete, "Удалить");
		KPK_Req req = new KPK_Req();
		req.S1 = t.Id;
		req.S2 = t.Owner;
		req.I1 = status;
		if (del)
			req.I2 = 1;
		Cmd(KPK_C.VPP_TASK_SET, req);
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (super.OnClick(w, x, y, button))
			return true;
		if (w == m_TabBtnPlayers) { ShowTab(TAB_PLAYERS); return true; }
		if (w == m_TabBtnFactions) { ShowTab(TAB_FACTIONS); return true; }
		if (w == m_TabBtnTasks) { ShowTab(TAB_TASKS); return true; }

		// players
		if (w == m_BtnInspect && m_PlayerList)
		{
			int pr = m_PlayerList.GetSelectedRow();
			array<ref KPK_PlayerEntry> players = KPK_Client.s_Vpp.Players;
			if (pr < 0 || pr >= players.Count())
			{
				OnMsg("Выберите игрока");
				return true;
			}
			KPK_Req ir = new KPK_Req();
			ir.S1 = players[pr].Callsign;
			Cmd(KPK_C.VPP_INSPECT, ir);
			return true;
		}
		if (w == m_BtnInspectOff)
		{
			Cmd(KPK_C.VPP_INSPECT, new KPK_Req());
			return true;
		}

		// factions
		KPK_VppFaction f = SelectedFaction();
		if (w == m_BtnEncDesc) { FactionOp(KPK_AdminOp.TOGGLE_ENC, "", KPK_EncField.DESCRIPTION); return true; }
		if (w == m_BtnEncLeader) { FactionOp(KPK_AdminOp.TOGGLE_ENC, "", KPK_EncField.LEADER); return true; }
		if (w == m_BtnEncMembers) { FactionOp(KPK_AdminOp.TOGGLE_ENC, "", KPK_EncField.MEMBERS); return true; }
		if (w == m_BtnEncLoc) { FactionOp(KPK_AdminOp.TOGGLE_ENC, "", KPK_EncField.LOCATION); return true; }
		if (w == m_BtnHidden) { FactionOp(KPK_AdminOp.TOGGLE_HIDDEN); return true; }
		if (w == m_BtnMates) { FactionOp(KPK_AdminOp.TOGGLE_MATES); return true; }
		if (w == m_BtnColor)
		{
			if (f)
				FactionOp(KPK_AdminOp.SET_COLOR, "", (f.ColorIndex + 1) % KPK_Const.PALETTE_SIZE);
			return true;
		}
		if (w == m_BtnSaveDesc) { FactionOp(KPK_AdminOp.SET_DESC, Val(m_EdDesc)); return true; }
		if (w == m_BtnSaveLoc) { FactionOp(KPK_AdminOp.SET_LOCATION, Val(m_EdLoc), 0); return true; }
		if (w == m_BtnLocMe) { FactionOp(KPK_AdminOp.SET_LOCATION, Val(m_EdLoc), 1); return true; }
		if (w == m_BtnLocClear) { FactionOp(KPK_AdminOp.CLEAR_LOCATION_POS); return true; }
		if (w == m_BtnEnroll) { FactionOp(KPK_AdminOp.ADD_MEMBER, Val(m_EdMember)); return true; }
		if (w == m_BtnRoleMember) { FactionOp(KPK_AdminOp.SET_ROLE, Val(m_EdMember), KPK_Role.MEMBER); return true; }
		if (w == m_BtnRoleDeputy) { FactionOp(KPK_AdminOp.SET_ROLE, Val(m_EdMember), KPK_Role.DEPUTY); return true; }
		if (w == m_BtnRoleLeader) { FactionOp(KPK_AdminOp.SET_ROLE, Val(m_EdMember), KPK_Role.LEADER); return true; }
		if (w == m_BtnKick) { FactionOp(KPK_AdminOp.KICK, Val(m_EdMember)); return true; }
		if (w == m_BtnCreateFaction)
		{
			FactionOp(KPK_AdminOp.CREATE, Val(m_EdNewFaction));
			if (m_EdNewFaction)
				m_EdNewFaction.SetText("");
			return true;
		}
		if (w == m_BtnRemoveFaction)
		{
			if (!f)
				return true;
			if (m_RemoveArm != f.Id)
			{
				m_RemoveArm = f.Id;
				SetText(m_BtnRemoveFaction, "Точно удалить?");
				return true;
			}
			m_RemoveArm = "";
			FactionOp(KPK_AdminOp.REMOVE);
			m_FactionSel = "";
			return true;
		}

		// tasks
		if (w == m_BtnTaskDone) { TaskSet(1, false); return true; }
		if (w == m_BtnTaskFail) { TaskSet(2, false); return true; }
		if (w == m_BtnTaskActive) { TaskSet(0, false); return true; }
		if (w == m_BtnTaskDelete) { TaskSet(0, true); return true; }
		if (w == m_BtnTaskTarget)
		{
			m_TaskTarget++;
			if (m_TaskTarget >= KPK_Client.s_Vpp.Factions.Count())
				m_TaskTarget = -1;
			RefreshTaskTarget();
			return true;
		}
		if (w == m_BtnTaskCreate)
		{
			KPK_Req tr = new KPK_Req();
			tr.S1 = Val(m_EdTaskTitle);
			tr.S2 = Val(m_EdTaskDesc);
			tr.S3 = Val(m_EdTaskReward);
			if (m_TaskTarget >= 0 && m_TaskTarget < KPK_Client.s_Vpp.Factions.Count())
				tr.S4 = KPK_Client.s_Vpp.Factions[m_TaskTarget].Id;
			Cmd(KPK_C.VPP_TASK_ADD, tr);
			m_EdTaskTitle.SetText("");
			m_EdTaskDesc.SetText("");
			m_EdTaskReward.SetText("");
			return true;
		}
		return false;
	}
};
