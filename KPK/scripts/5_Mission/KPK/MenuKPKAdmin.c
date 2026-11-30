// The «KPK Admin» button of the VPPAdminTools panel (permission MenuKPKAdmin to see the button, KPK:Admin
// checked by the server). It opens the admin KPK «Куратор» right away, without the device in the inventory:
// players and admins, viewing a player's KPK, faction management, tasks for everybody.
modded class VPPAdminHud
{
	override void DefineButtons()
	{
		super.DefineButtons();
		InsertButton("MenuKPKAdmin", "KPK Admin", "KPK/data/kpk_vpp_icon_ca.paa", "КПК-А «Куратор»: игроки, просмотр КПК, группировки, задания");
	}
};

// Not a window of its own: the press closes the VPP panel and opens «Куратор».
class MenuKPKAdmin extends AdminHudSubMenu
{
	override void OnCreate(Widget RootW)
	{
		super.OnCreate(RootW);
		// VPP needs a widget for every sub menu; an empty hidden frame
		M_SUB_WIDGET = CreateWidgets("KPK/gui/layouts/kpk_frame.layout");
		M_SUB_WIDGET.Show(false);
	}

	override void ShowSubMenu()
	{
		m_IsVisible = false;
		if (M_SUB_WIDGET)
			M_SUB_WIDGET.Show(false);
		VPPAdminHud hud = VPPAdminHud.Cast(GetVPPUIManager().GetMenuByType(VPPAdminHud));
		if (hud && hud.IsShowing())
			hud.HideMenu();
		KPK_Client.RequestOpenAdmin();
	}
};
