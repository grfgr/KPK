// VPPAdminTools: the KPK admins are the players with the permission KPK:Admin (VPP → Permission Editor).
// The permission is registered when VPP starts its plugins, so it shows up in the editor.
modded class ChatCommandManager
{
	override void OnInit()
	{
		super.OnInit();
		GetPermissionManager().AddPermissionType({KPK_Server.PERM_ADMIN});
		// the «KPK Admin» button of the VPP panel (opens «Куратор» without the device)
		GetPermissionManager().AddPermissionType({"MenuKPKAdmin"});
	}
};
