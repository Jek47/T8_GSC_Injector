#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <GoldHEN.h> // before main.h: types.h defines p and v as macros
#include "../include/main.h"

s32 scePadReadState_hook(s32 handle, OrbisPadData* pad_data)
{
    s32 ret = 0;
    ret = scePadReadStateExt(handle, pad_data);
    if (ret)
		return ret;
	if (pad_data->buttons == PAD_BUTTON_TOGGLE_INPUTS && !g_busy)
	{
		g_busy = 1;
		g_inputs = !g_inputs;
		if (!g_inputs)
			snprintf(g_notif_str, sizeof(g_notif_str), "%s\n\nInputs disabled", g_notif_pfx);
		else
			snprintf(g_notif_str, sizeof(g_notif_str), "%s\n\nInputs re-enabled", g_notif_pfx);
		notif(TEX_ICON_SYSTEM, g_notif_str);
		sleep(BUSY_INTERRUPT_S);
		g_busy = 0;
	}	
	if (!g_busy && g_inputs)
	{
		switch (pad_data->buttons)
		{
			case PAD_BUTTON_INJECT:
				g_busy = 1;
				inject();
				break;
			case PAD_BUTTON_NEXT_GSC:
				g_busy = 1;
				switch_gsc(1);
				break;
			case PAD_BUTTON_PREV_GSC:
				g_busy = 1;
				switch_gsc(0);
				break;
		}
	}
	return ret;
}

s32 attr_public plugin_load(s32 argc, const char* argv[])
{
	snprintf(g_gsc_dir_str, sizeof(g_gsc_dir_str), "/data/T8 GSC Injector");
	if (!dir_or_file_exist(g_gsc_dir_str, 0))
		sceKernelMkdir(g_gsc_dir_str, 0777);

	char module[256];
    snprintf(module, sizeof(module), "/%s/common/lib/%s", sceKernelGetFsSandboxRandomWord(), "libScePad.sprx");
    s32 libScePad = 0;
    sys_dynlib_load_prx(module, &libScePad);
	if (!libScePad)
	{
		snprintf(g_notif_str, sizeof(g_notif_str), "%s\n\nFailed, error code 0%d", g_notif_pfx, ++g_errcode);
		notif(TEX_ICON_SYSTEM, g_notif_str);
		return 0;
	}

	g_pshellcode = (Patcher*)malloc(sizeof(Patcher));
    Patcher_Construct(g_pshellcode);

    u8 xor_edx_edx[5] = { 0x31, 0xD2, 0x90, 0x90, 0x90 };
    Patcher_Install_Patch(g_pshellcode, (u64)scePadReadStateExt, xor_edx_edx, sizeof(xor_edx_edx));
	
	HOOK32(scePadReadState);

	// one startup message (its own buffer: g_notif_str is too small)
	char intro[512];
	snprintf(intro, sizeof(intro),
		"%s\nMade with ❤️ by 0xEB_0xFE\n"
		"Ported to BO4 by Jek47\n"
		"\uF888 + \uF886/\uF887: select a gsc\n"
		"\uF888 + \uF88D: inject\n"
		"\uF888 + OPTIONS: toggle on/off",
		g_notif_pfx, VERSION);
	notif(TEX_ICON_SYSTEM, intro);

	return 0;
}

s32 attr_public plugin_unload(s32 argc, const char* argv[])
{
	UNHOOK(scePadReadState);
	Patcher_Destroy(g_pshellcode);
    free(g_pshellcode);
	
	return 0;
}

s32 attr_module_hidden module_start(s64 argc, const void *args)
{
    return 0;
}

s32 attr_module_hidden module_stop(s64 argc, const void *args)
{
    return 0;
}

v query_files(const char* dir_path)
{
	if (g_files_count)
		for (u8 i = 0; i < g_files_count; i++)
			free(g_files_strarr[i]);
	g_files_count = get_files_from_dir(dir_path, g_files_strarr, TRUE, 0);
}

static v say(const char* msg, const char* detail)
{
	snprintf(g_notif_str, sizeof(g_notif_str), "%s\n\n%s\n%s", g_notif_pfx, msg, detail);
	notif(TEX_ICON_SYSTEM, g_notif_str);
}

static v do_inject()
{
	struct proc_info info;
	memset(&info, 0, sizeof(info));
	sys_sdk_proc_info(&info);
	if (!info.base_address || strcmp(info.version, T8_GAME_VERSION) != 0)
	{
		say("Needs BO4 " T8_GAME_VERSION ", found", info.version);
		return;
	}

	query_files(g_gsc_dir_str);
	if (!g_files_count)
	{
		say("No file detected ?", g_gsc_dir_str);
		return;
	}
	if (strlen(g_current_gsc_str) == 0)
		snprintf(g_current_gsc_str, sizeof(g_current_gsc_str), "%s", g_files_strarr[0]);

	s32 file_size = get_file_size(g_current_gsc_str);
	FILE* file = file_size > 0 ? fopen(g_current_gsc_str, "rb") : NULL;
	u8* data = file ? malloc(file_size) : NULL;
	if (data && fread(data, 1, file_size, file) == (size_t)file_size)
	{
		const T8Pool* pool = (const T8Pool*)(info.base_address + T8_POOL_TABLE) + T8_ASSET_SPT;
		const char* hook = "";
		T8Result r = t8_inject(pool, data, file_size, &hook);
		if (r == T8_OK)
		{
			const char* slash = strrchr(g_current_gsc_str, '/');
			const char* name = slash ? slash + 1 : g_current_gsc_str;
			char done[512];
			snprintf(done, sizeof(done), "%s\n\nInjected: %s\nHook: %s", g_notif_pfx, name, hook);
			notif(TEX_ICON_SYSTEM, done);
		}
		else
			say("Injection failed", t8_strerror(r));
	}
	else
		say("Can't read file", g_current_gsc_str);

	free(data);
	if (file)
		fclose(file);
}

v inject()
{
	do_inject();
	sleep(BUSY_INTERRUPT_S);
	g_busy = 0; /* also after errors, so the buttons never lock up */
}

v switch_gsc(u8 next_or_prev)
{
	query_files(g_gsc_dir_str);
	if (!g_files_count)
	{
		snprintf(g_notif_str, sizeof(g_notif_str),  "%s\n\nNo file detected ?", g_notif_pfx);
		notif(TEX_ICON_SYSTEM, g_notif_str);
		return;
	}
	switch (next_or_prev)
    {
        case 1:
			if (g_current_gsc_index + 1 < g_files_count)
				g_current_gsc_index++;
			else
				g_current_gsc_index = 0;
        	strcpy(g_current_gsc_str, g_files_strarr[g_current_gsc_index]);
			snprintf(g_notif_str, sizeof(g_notif_str), "%s\n\n\uF887  (%d/%d)\n%s", g_notif_pfx, g_current_gsc_index + 1, g_files_count, g_current_gsc_str);
			break;
        default:
            if (g_current_gsc_index > 0 && g_current_gsc_index < g_files_count)
                g_current_gsc_index--;
            else
                g_current_gsc_index = g_files_count - 1;
			strcpy(g_current_gsc_str, g_files_strarr[g_current_gsc_index]);
			snprintf(g_notif_str, sizeof(g_notif_str), "%s\n\n\uF886  (%d/%d)\n%s", g_notif_pfx, g_current_gsc_index + 1, g_files_count, g_current_gsc_str);
			break;
    }

	notif(TEX_ICON_SYSTEM, g_notif_str);

	sleep(BUSY_INTERRUPT_S);
	g_busy = 0;
}
