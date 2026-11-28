/*
 * Adapted from LightningMods/Itemzflow itemzflow/include/sfo.hpp.
 * Upstream revision: 4013e1ef188672db63346fef4221b1d8f4f13f02.
 * GPL-3.0-or-later. Changes: make template dispatch standard C++17 and
 * reject malformed/short data before reads; see docs/UPSTREAMS.md.
 */
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

#define u8  uint8_t
#define u16 uint16_t
#define u32 uint32_t
#define u64 uint64_t
#define s8  int8_t
#define s16 int16_t
#define s32 int32_t
#define s64 int64_t
#define unat uintptr_t

struct SfoHeader {
	u32 magic;
	u32 version;
	u32 keyTabOffs;
	u32 dataTabOffs;
	u32 entryCount;
};

struct SfoEntry {
	u16 keyOffs;
	u16 paramFmt;
	u32 paramLen;
	u32 paramMax;
	u32 dataOffs;
};


enum FmtParam : u16 {
	Fmt_StrS	= 0x004,
	Fmt_Utf8	= 0x204,
	Fmt_SInt32	= 0x404,

	Fmt_Invalid = 0x000
};


class SfoReader
{
	u64 size=0;
	const u8* data=nullptr;

	SfoHeader* hdr=nullptr;
	SfoEntry* entries=nullptr;


	static bool isNum (SfoEntry* e) { return (e &&  e->paramFmt==Fmt_SInt32); }
	static bool isText(SfoEntry* e) { return (e && (e->paramFmt==Fmt_StrS || Fmt_Utf8==e->paramFmt)); }

public:

	void setData(const u8* sfoData = nullptr, const u64 sfoSize = 0)
	{
		if (sfoData && sfoSize >= sizeof(SfoHeader)) {
			data = sfoData;
			size = sfoSize;

			hdr     = (SfoHeader*)(data);
			entries = (SfoEntry *)(data + sizeof(SfoHeader));
		}
	}

	SfoReader(const u8* sfoData = nullptr, const u64 sfoSize = 0)
	{
		setData(sfoData, sfoSize);
	}
	
	SfoReader(const std::vector<u8>& sfoData)
	{
		if (!sfoData.empty()) setData(sfoData.data(), sfoData.size());
	}

	template<typename T>
	inline T operator[](SfoEntry* e)
	{
		if constexpr (std::is_same_v<T, std::string>) {
			return GetString(e);
		} else if constexpr (std::is_same_v<T, u64>) {
			return static_cast<T>(GetValue(e));
		} else {
			T rv{};
			std::vector<u8> eData;
			if (getEntryData(e, eData) && eData.size() >= sizeof(T))
				std::memcpy(&rv, eData.data(), sizeof(T));
			return rv;
		}
	}


	inline SfoEntry* _ent(u32 index)	//  operator[]
	{
		if (hdr && entries && index < hdr->entryCount && size > (sizeof(SfoHeader)+sizeof(SfoEntry)*index))
			return &entries[index];

		return nullptr;
	}

#if 0
	template<typename T> T operator[](const std::string key)
	{
		for (u32 i=0; i<hdr->entryCount; i++) {
			SfoEntry *e = &entries[i];
			std::string k;
			if (getEntryKey(e, k) && k==key) {
				return (T)this->operator[](e);
			}
		}
		return T();
	}
	template<typename T> T operator[](const char* key)
	{
		return this->operator[](std::string(key));
	}
#endif

	template<typename T> T GetValueFor(const std::string key)
	{
		if (!hdr || !entries) return T();
		for (u32 i=0; i<hdr->entryCount; i++) {
			SfoEntry *e = _ent(i); // &entries[i];
			std::string k;
			if (e && getEntryKey(e, k) && k==key) {
				if constexpr (std::is_same_v<T, std::string>) return GetString(e);
				else if constexpr (std::is_same_v<T, u64>) return static_cast<T>(GetValue(e));
				else return this->operator[]<T>(e);
			}
		}
		return T();
	}
#if 0
	template<typename T> T GetValueFor(const char* key)
	{
		return GetValueFor<std::string>(std::string(key));
	}
#endif

	inline bool getEntryKey(SfoEntry* e, std::string& keyStr)
	{
		if (!hdr || !data || !e) return false;
		unat fileOffs = hdr->keyTabOffs + e->keyOffs;

		keyStr = "INVALID";
		if (fileOffs < size) {	// ParamLen2 ?
			keyStr = std::string((const char*)(data + fileOffs));
			return true;
		}
		return false;
	}
	inline bool getEntryKey(u32 index, std::string& keyStr)
	{
		SfoEntry *e = _ent(index);	//this->operator[](index);
		return e && getEntryKey(e, keyStr);
	}

	inline bool getEntryData(SfoEntry* e, std::vector<u8>& entData)
	{
		if (!hdr || !data || !e) return false;
		entData.clear();
		u64 fileOffs = hdr->dataTabOffs + e->dataOffs;
		if (fileOffs <= size && e->paramLen <= size - fileOffs) {
			entData.resize(e->paramLen);
			memcpy(&entData[0], data + fileOffs, e->paramLen);
			return true;
		}
		return false;
	}
	inline bool getEntryData(u32 index, std::vector<u8>& data)
	{
		SfoEntry *e = _ent(index);	//this->operator[](index);
		return e && getEntryData(e, data);
	}
	
	std::string GetKey(SfoEntry *e, std::string defVal= std::string())
	{
		std::string s(defVal);

		if(!getEntryKey(e,s)) {
			log_debug("GetKey() failed!");
		}
		return s;
	}

	std::string GetString(SfoEntry *e, std::string defVal= std::string(), bool* res=nullptr)
	{
		if (res) *res=false;
		std::string s(defVal);

		if (e && isText(e)) {
			std::vector<u8> eData;
			if(getEntryData(e,eData) && !eData.empty()) {
				const auto* end = static_cast<const u8*>(std::memchr(eData.data(), '\0', eData.size()));
				if (!end) return s;
				s.assign(reinterpret_cast<const char*>(eData.data()),
					static_cast<std::size_t>(end - eData.data()));
				if (res) *res=true;
			}
		}
		return s;
	}
	std::string GetString(u32 index, std::string defVal=std::string(), bool* res=nullptr)
	{
		SfoEntry *e = _ent(index);		// this->operator[](index);
		return GetString(e,defVal,res);
	}

	u32 GetValue(SfoEntry *e, u32 defVal=~0, bool* res=nullptr)
	{
		if (res) *res=false;
		u32 rv=defVal;

		if (e && isNum(e)) {
			std::vector<u8> eData;
			if(getEntryData(e,eData) && eData.size() >= sizeof(u32)) {
				std::memcpy(&rv, eData.data(), sizeof(u32));
				if (res) *res=true;
			}
		}
		return rv;
	}

	// T must be integer
	template<typename T> inline T GetValue(SfoEntry *e, T defVal=~0, bool* res=nullptr)
	{
		return T(GetValue(e,defVal,res));
	}

	template<typename T> inline T GetValue(u32 index, T defVal=~0, bool* res=nullptr)
	{
		SfoEntry *e = _ent(index);// this->operator[](index);
		return T(GetValue(e,defVal,res));
	}



	void printEntries()
	{
		for (u32 i=0; i<hdr->entryCount; i++) {
			SfoEntry *e=&entries[i];
			log_debug("SfoEntry[%d]: \"%20s\" fmt: 0x%X len: %d ", i, GetKey(e).c_str(), e->paramFmt, e->paramLen);
			if (isNum(e)) log_debug("0x%08X", GetValue(e));	//u32(this->operator[](e)));
			else if (isText(e)) log_debug("\"%s\"", GetString(e).c_str());
			else log_debug("ERROR unknown fmt?");
		}
	}



};
