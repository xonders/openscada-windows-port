
//OpenSCADA module DAQ.System file: da_proc.cpp
/***************************************************************************
 *   Copyright (C) 2024-2025 by Roman Savochenko, <roman@oscada.org>       *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; version 2 of the License.               *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#ifdef _WIN32
# ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
# endif
# ifndef NOMINMAX
#  define NOMINMAX
# endif
# include <windows.h>
# include <tlhelp32.h>
# include <psapi.h>
#else
# include <dirent.h>
#endif
#include <unistd.h>
#include <stddef.h>
#include <errno.h>
#include <algorithm>

#include <tsys.h>

#include "os_contr.h"
#include "da_proc.h"

using namespace SystemCntr;

#ifdef _WIN32
static inline string prcWideToUtf8( const WCHAR *ws )
{
    if(!ws || !*ws) return "";
    int need = WideCharToMultiByte(CP_UTF8, 0, ws, -1, NULL, 0, NULL, NULL);
    if(need <= 1) return "";
    string out(need - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws, -1, &out[0], need, NULL, NULL);
    return out;
}
#endif

//*************************************************
//* Proc                                           *
//*************************************************
Proc::Proc( )
{
    //Process' value structure
    fldAdd(new TFld("UserLoad",trS("User loading (%)"),TFld::Real,TFld::NoWrite));
    fldAdd(new TFld("SystemLoad",trS("System loading (%)"),TFld::Real,TFld::NoWrite));

    fldAdd(new TFld("FDSize",trS("Number of file descriptor slots currently"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmPeak",trS("Peak virtual memory size (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmSize",trS("Virtual memory size (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmLck",trS("Locked memory size (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmPin",trS("Pinned memory size (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmHWM",trS("Peak resident set size (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmRSS",trS("Resident set size (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("RssAnon",trS("Size of resident anonymous memory (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("RssFile",trS("Size of resident file mappings (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("RssShmem",trS("Size of resident shared memory (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmData",trS("Size of data segment (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmStk",trS("Size of stack segment (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmExe",trS("Size of text segment (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmLib",trS("Shared library code size (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmPTE",trS("Page table entries size (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("VmSwap",trS("Swapped-out virtual memory size by anonymous private pages (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("HugetlbPages",trS("Size of hugetlb memory portions (KiB)"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("Threads",trS("Number of threads in process"),TFld::Integer,TFld::NoWrite));
    fldAdd(new TFld("Processes",trS("Number of processes"),TFld::Integer,TFld::NoWrite));
}

void Proc::init( TMdPrm *prm, bool update )
{
    DA::init(prm, update);
    if(!update) {
	if(prm->daData) delete (TElem*)prm->daData;
	prm->daData = new tval;
    }

    if(!update) {
	TCfg &cSubt = prm->cfg("SUBT");
	//cSubt.fld().setDescr(_("Process"));
	cSubt.fld().setFlg(cSubt.fld().flg()|TFld::SelEdit);
    }
}

void Proc::deInit( TMdPrm *prm )
{
    delete (tval*)prm->daData; prm->daData = NULL;
    DA::deInit(prm);

    TCfg &cSubt = prm->cfg("SUBT");
    cSubt.fld().setFlg(cSubt.fld().flg()&~(TFld::SelEdit));
}

void Proc::cfgChange( TMdPrm *prm, TCfg &co, const TVariant &pc )
{
    if(co.name() == "SUBT" && (tval*)prm->daData) ((tval*)prm->daData)->tmUpd = 0;
}

void Proc::getVal( TMdPrm *prm )
{
    string prcTmpl = prm->cfg("SUBT").getS(), pNm;
    tval *tv = (tval*)prm->daData;
#ifdef _WIN32
    map<string, int64_t> rdSum;
    double userLoadSum = 0, sysLoadSum = 0;
    bool hasLoad = false;

    // Build PID -> thread count map (also used to refresh prcCache when needed)
    map<int, DWORD> thrMap;
    bool needCache = (prcTmpl.empty() ? false : (prcTmpl != SELF_PROC && (tv->tmUpd == 0 || (SYS->sysTm()-tv->tmUpd) > PIDS_CACHE_UPD_TM)));
    if(prcTmpl.empty()) { tv->tmUpd = 0; tv->prcCache.clear(); }
    else if(prcTmpl == SELF_PROC && tv->tmUpd == 0) {
	tv->prcCache.clear();
	tv->tmUpd = SYS->sysTm();
	tv->prcCache.push_back((int)GetCurrentProcessId());
    }

    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if(hSnap != INVALID_HANDLE_VALUE) {
	if(needCache) { tv->prcCache.clear(); tv->tmUpd = SYS->sysTm(); }
	bool isRE = (prcTmpl.size() >= 2 && prcTmpl[0] == '/' && prcTmpl[prcTmpl.size()-1] == '/');
	PROCESSENTRY32W pe;
	pe.dwSize = sizeof(pe);
	if(Process32FirstW(hSnap, &pe)) {
	    do {
		thrMap[(int)pe.th32ProcessID] = pe.cntThreads;
		if(needCache) {
		    string exeNm = prcWideToUtf8(pe.szExeFile);
		    if((!isRE && _stricmp(exeNm.c_str(), prcTmpl.c_str()) == 0) ||
		       (isRE && TRegExp(prcTmpl.substr(1, prcTmpl.size() - 2)).test(exeNm)))
			tv->prcCache.push_back((int)pe.th32ProcessID);
		}
	    } while(Process32NextW(hSnap, &pe));
	}
	CloseHandle(hSnap);
    }

    int64_t tmCur = TSYS::curTime(CLOCK_MONOTONIC),
	    tmDiffCentMs = (tv->tmRd > 0) ? (tmCur - tv->tmRd) / 10000 : 0;

    DWORD selfPid = GetCurrentProcessId();
    rdSum["Processes"] = (int64_t)tv->prcCache.size();
    for(unsigned iPid = 0; iPid < tv->prcCache.size(); ++iPid) {
	int pid = tv->prcCache[iPid];
	map<int, DWORD>::iterator itT = thrMap.find(pid);
	if(itT != thrMap.end()) rdSum["Threads"] += (int64_t)itT->second;

	bool isSelf = ((DWORD)pid == selfPid);
	HANDLE hProc = isSelf ? GetCurrentProcess() : OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, (DWORD)pid);
	if(!hProc && !isSelf) hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)pid);
	if(!hProc) continue;

	PROCESS_MEMORY_COUNTERS_EX pmc;
	memset(&pmc, 0, sizeof(pmc));
	pmc.cb = sizeof(pmc);
	if(GetProcessMemoryInfo(hProc, (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
	    rdSum["VmRSS"]  += (int64_t)(pmc.WorkingSetSize / 1024ULL);
	    rdSum["VmHWM"]  += (int64_t)(pmc.PeakWorkingSetSize / 1024ULL);
	    rdSum["VmSize"] += (int64_t)(pmc.PrivateUsage / 1024ULL);
	    rdSum["VmData"] += (int64_t)(pmc.PrivateUsage / 1024ULL);
	    rdSum["VmSwap"] += (int64_t)(pmc.PagefileUsage / 1024ULL);
	    rdSum["VmPeak"] += (int64_t)(pmc.PeakPagefileUsage / 1024ULL);
	}

	DWORD hCnt = 0;
	if(GetProcessHandleCount(hProc, &hCnt))
	    rdSum["FDSize"] += (int64_t)hCnt;

	FILETIME ftCreate, ftExit, ftKernel, ftUser;
	if(GetProcessTimes(hProc, &ftCreate, &ftExit, &ftKernel, &ftUser)) {
	    unsigned long long sysTime  = ((((unsigned long long)ftKernel.dwHighDateTime << 32) | ftKernel.dwLowDateTime) / 100000ULL);
	    unsigned long long userTime = ((((unsigned long long)ftUser.dwHighDateTime   << 32) | ftUser.dwLowDateTime)   / 100000ULL);
	    while(iPid >= tv->userTime.size()) tv->userTime.push_back(userTime);
	    while(iPid >= tv->sysTime.size())  tv->sysTime.push_back(sysTime);
	    if(tmDiffCentMs > 0) {
		if(userTime >= tv->userTime[iPid]) userLoadSum += 100.0 * (double)(userTime - tv->userTime[iPid]) / (double)tmDiffCentMs;
		if(sysTime  >= tv->sysTime[iPid])  sysLoadSum  += 100.0 * (double)(sysTime  - tv->sysTime[iPid])  / (double)tmDiffCentMs;
		hasLoad = true;
	    }
	    tv->userTime[iPid] = userTime;
	    tv->sysTime[iPid]  = sysTime;
	}

	if(!isSelf) CloseHandle(hProc);
    }

    tv->tmRd = tmCur;

    if(hasLoad) {
	prm->vlAt("UserLoad").at().setR(userLoadSum, 0, true);
	prm->vlAt("SystemLoad").at().setR(sysLoadSum, 0, true);
    } else {
	prm->vlAt("UserLoad").at().setR(EVAL_REAL, 0, true);
	prm->vlAt("SystemLoad").at().setR(EVAL_REAL, 0, true);
    }

    for(map<string, int64_t>::iterator iSum = rdSum.begin(); iSum != rdSum.end(); ++iSum)
	prm->vlAt(iSum->first).at().setI(iSum->second, 0, true);

    for(int iFld = 0; iFld < (int)fldSize(); ++iFld) {
	pNm = fldAt(iFld).name();
	if(pNm == "UserLoad" || pNm == "SystemLoad") continue;
	if(rdSum.find(pNm) == rdSum.end())
	    prm->vlAt(pNm).at().setI(EVAL_INT, 0, true);
    }
#else
    char buf[256];
    string comm, commL;
    long tVl;
    map<string, long>	rdSum;
    DIR *IdDir = NULL;
    FILE *f = NULL;
    bool isRE = false;

    //Processing the PIDs cache
    if(prcTmpl.empty())	tv->tmUpd = 0;
    // Forcing to SELF
    else if(prcTmpl == SELF_PROC) {
	if(tv->tmUpd == 0) { tv->prcCache.clear(); tv->tmUpd = SYS->sysTm(); tv->prcCache.push_back(getpid()); }
    }
    // Search for proper PIDs
    else if((tv->tmUpd == 0 || (SYS->sysTm()-tv->tmUpd) > PIDS_CACHE_UPD_TM) && (IdDir=opendir("/proc"))) {
	tv->prcCache.clear();
	tv->tmUpd = SYS->sysTm();

	dirent *scan_dirent = (dirent*)malloc(offsetof(dirent,d_name) + NAME_MAX + 1);
	for(dirent *sRez = NULL; readdir_r(IdDir,scan_dirent,&sRez) == 0 && sRez; )
	    if(isdigit(sRez->d_name[0]) && (comm=devRead(string(sRez->d_name)+"/comm")) != EVAL_STR &&
		    ((!(isRE=(prcTmpl[0] == '/' && prcTmpl[prcTmpl.size()-1] == '/')) && comm == prcTmpl) ||
			(isRE && TRegExp(prcTmpl.substr(1,prcTmpl.size()-2)).test(((commL=devRead(string(sRez->d_name)+"/cmdline",true)).size()?commL:comm)))))
		tv->prcCache.push_back(s2i(sRez->d_name));
	free(scan_dirent);

	closedir(IdDir);
    }

    int64_t tmCur = TSYS::curTime(CLOCK_MONOTONIC),
	    tmDiffCentMs = (tmCur-tv->tmRd) / 10000;

    //Processing the PIDs list
    rdSum["Processes"] = tv->prcCache.size();
    for(unsigned iPid = 0; iPid < tv->prcCache.size(); ++iPid) {
	//Reading /proc/{PID}/status mostly for memory data
	if((f=fopen(("/proc/"+i2s(tv->prcCache[iPid])+"/status").c_str(),"r"))) {
	    while(fgets(buf,sizeof(buf),f) != NULL)
		for(int iFld = 0; iFld < (int)fldSize(); ++iFld) {
		    pNm = fldAt(iFld).name();
		    if(sscanf(buf,TSYS::strMess("%s: %%ld",pNm.c_str()).c_str(),&tVl))
			rdSum[pNm] += tVl;
		}

	    if(fclose(f) != 0)
		mess_warning(prm->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);
	}

	//Reading /proc/{PID}/stat for CPU using and other missing in /status data
	if((f=fopen(("/proc/"+i2s(tv->prcCache[iPid])+"/stat").c_str(),"r"))) {
	    char status;
	    int ppid, gid, ttyNo, niceLevel;
	    unsigned long long userTime, sysTime;
	    // With spare fields for possible obtaining in the future
	    if(fscanf(f,"%*d %*s %c %d %d %*d %d %*d %*u %*u %*u %*u %*u %llu %llu %*d %*d %*d %d %*u %*u %*d",
		&status,&ppid,&gid,&ttyNo,&userTime,&sysTime,&niceLevel) == 7)
	    {
		while(iPid >= tv->userTime.size()) tv->userTime.push_back(userTime);
		if(tmDiffCentMs && userTime >= tv->userTime[iPid])
		    rdSum["UserLoad"] += 100.0*(userTime-tv->userTime[iPid])/tmDiffCentMs;
		tv->userTime[iPid] = userTime;

		while(iPid >= tv->sysTime.size()) tv->sysTime.push_back(sysTime);
		if(tmDiffCentMs && sysTime >= tv->sysTime[iPid])
		    rdSum["SystemLoad"] += 100.0*(sysTime-tv->sysTime[iPid])/tmDiffCentMs;
		tv->sysTime[iPid] = sysTime;
	    }

	    if(fclose(f) != 0)
		mess_warning(prm->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);
	}
    }

    tv->tmRd = tmCur;

    //Writing all accumulated values
    for(map<string,long>::iterator iSum = rdSum.begin(); iSum != rdSum.end(); ++iSum)
	prm->vlAt(iSum->first).at().setI(iSum->second, 0, true);

    //Setting EVAL
    for(int iFld = 0; iFld < (int)fldSize(); ++iFld)
	if(rdSum.find((pNm=fldAt(iFld).name())) == rdSum.end())
	    prm->vlAt(pNm).at().setI(EVAL_INT, 0, true);
#endif
}

void Proc::dList( vector<string> &list, TMdPrm *prm )
{
    list.push_back(SELF_PROC);

#ifdef _WIN32
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if(hSnap != INVALID_HANDLE_VALUE) {
	PROCESSENTRY32W pe;
	pe.dwSize = sizeof(pe);
	if(Process32FirstW(hSnap, &pe)) {
	    do {
		string exeNm = prcWideToUtf8(pe.szExeFile);
		if(!exeNm.empty() && std::find(list.begin(), list.end(), exeNm) == list.end())
		    list.push_back(exeNm);
	    } while(Process32NextW(hSnap, &pe));
	}
	CloseHandle(hSnap);
    }
#else
    string s_val;
    DIR *IdDir = NULL;
    if((IdDir=opendir("/proc"))) {
	dirent *scan_dirent = (dirent*)malloc(offsetof(dirent,d_name) + NAME_MAX + 1);
	for(dirent *sRez = NULL; readdir_r(IdDir,scan_dirent,&sRez) == 0 && sRez; )
	    if(isdigit(sRez->d_name[0]) && (s_val=devRead(string(sRez->d_name)+"/comm")) != EVAL_STR &&
		    std::find(list.begin(),list.end(),s_val) == list.end())
		list.push_back(s_val);
	free(scan_dirent);

	closedir(IdDir);
    }
#endif
}

string Proc::devRead( const string &file, bool withZero )
{
#ifdef _WIN32
    return EVAL_STR;
#else
    string rez = EVAL_STR;

    if(withZero) {
	vector<TVariant> prms;
	prms.push_back(TSYS::strMess("/proc/%s",file.c_str()));
	rez = SYS->objFuncCall("fileRead", prms, "root").getS();
	for(unsigned iCh = 0; iCh < rez.size(); ++iCh)
	    if(rez[iCh] == 0) rez[iCh] = ' ';
    }
    else {
	FILE *f = fopen(TSYS::strMess("/proc/%s",file.c_str()).c_str(), "r");
	if(f) {
	    rez = "";
	    char buf[256];
	    while(fgets(buf,sizeof(buf),f) != NULL) rez.append(buf);
	    if(rez.size() && rez[rez.size()-1] == '\n') rez.erase(rez.size()-1, 1);
	    if(fclose(f) != 0)
		mess_warning(mod->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);
	}
    }

    return rez;
#endif
}
