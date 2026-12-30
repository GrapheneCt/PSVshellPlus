#pragma once

#include <kernel.h>
#include <paf.h>

#include "psvs.h"

#define PSVS_PROFILES_DIR "ur0:data/PSVshell/profiles/"
#define PSVS_VERSION_VER    "PSVS0300"

namespace psvs
{
	class Profile
	{
	public:

		static void Init();

		static Profile *Load();

		static void Delete();

		Profile();

		Profile(const char *path);

		~Profile();

		void Save();

		char m_ver[8];
		uint32_t m_lock;
		int32_t m_clock[PSVS_OC_DEVICE_MAX];

	private:
	};

}