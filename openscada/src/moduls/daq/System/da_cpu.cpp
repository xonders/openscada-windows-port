
//OpenSCADA module DAQ.System file: da_cpu.cpp
/***************************************************************************
 *   Copyright (C) 2005-2026 by Roman Savochenko, <roman@oscada.org>       *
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
# include <powrprof.h>
#else
# include <sys/times.h>
#endif
#include <errno.h>

#include <tsys.h>

#include "os_contr.h"
#include "da_cpu.h"

using namespace SystemCntr;

#ifdef _WIN32
struct OSCD_SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION {
    LARGE_INTEGER IdleTime;
    LARGE_INTEGER KernelTime;
    LARGE_INTEGER UserTime;
    LARGE_INTEGER DpcTime;
    LARGE_INTEGER InterruptTime;
    ULONG InterruptCount;
};

struct OSCD_PROCESSOR_POWER_INFORMATION {
    ULONG Number;
    ULONG MaxMhz;
    ULONG CurrentMhz;
    ULONG MhzLimit;
    ULONG MaxIdleState;
    ULONG CurrentIdleState;
};

typedef LONG (WINAPI *OSCD_NtQuerySystemInformationFn)(ULONG, PVOID, ULONG, PULONG);
#endif

//*************************************************
//* CPU                                           *
//*************************************************
CPU::CPU( )	{ }

CPU::~CPU( )	{ }

void CPU::updGen( bool cntr )
{
    string tVl, tVl1;
    float SYS_F = 0;

    if(!((!contN() && !cntr) || (contN() && cntr))) return;

    ResAlloc res(mRes, true);

#ifdef _WIN32
    unsigned cpuCnt = vmax(1, SYS->nCPU());

    //CPU Load via NtQuerySystemInformation(SystemProcessorPerformanceInformation = 8)
    if(!fldPresent("load")) {
	fldAdd(new TFld("load",trS("Load whole, system, user, idle\nIn %"),TFld::Real,TFld::NoWrite));
	fldAdd(new TFld("sys","",TFld::Real,TFld::NoWrite));
	fldAdd(new TFld("user","",TFld::Real,TFld::NoWrite));
	fldAdd(new TFld("idle","",TFld::Real,TFld::NoWrite));
    }

    static OSCD_NtQuerySystemInformationFn ntQuery =
	(OSCD_NtQuerySystemInformationFn)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQuerySystemInformation");

    vector<OSCD_SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION> sppi(cpuCnt);
    ULONG retLen = 0;
    bool gotPerCore = ntQuery && (ntQuery(8, sppi.data(), (ULONG)(sppi.size() * sizeof(sppi[0])), &retLen) == 0);
    unsigned gotCnt = gotPerCore ? (unsigned)(retLen / sizeof(sppi[0])) : 0;
    if(gotCnt > cpuCnt) gotCnt = cpuCnt;

    if(gotCnt > 0) {
	while(load.size() < gotCnt + 1) load.push_back(tval());
	unsigned long long totUser = 0, totSys = 0, totIdle = 0;
	for(unsigned i = 0; i < gotCnt; ++i) {
	    unsigned long long idle = (sppi[i].IdleTime.QuadPart > 0) ? (unsigned long long)sppi[i].IdleTime.QuadPart : 0;
	    unsigned long long kern = (sppi[i].KernelTime.QuadPart > 0) ? (unsigned long long)sppi[i].KernelTime.QuadPart : 0;
	    unsigned long long sys  = (kern > idle) ? (kern - idle) : 0;
	    unsigned long long user = (sppi[i].UserTime.QuadPart > 0) ? (unsigned long long)sppi[i].UserTime.QuadPart : 0;
	    totIdle += idle; totSys += sys; totUser += user;
	}

	string resLoad, resSys, resUser, resIdle;
	for(unsigned idx = 0; idx <= gotCnt; ++idx) {
	    unsigned long long idle, sys, user;
	    if(idx == 0) { idle = totIdle; sys = totSys; user = totUser; }
	    else {
		unsigned i = idx - 1;
		idle = (sppi[i].IdleTime.QuadPart > 0) ? (unsigned long long)sppi[i].IdleTime.QuadPart : 0;
		unsigned long long kern = (sppi[i].KernelTime.QuadPart > 0) ? (unsigned long long)sppi[i].KernelTime.QuadPart : 0;
		sys  = (kern > idle) ? (kern - idle) : 0;
		user = (sppi[i].UserTime.QuadPart > 0) ? (unsigned long long)sppi[i].UserTime.QuadPart : 0;
	    }
	    bool hasPrev = (load[idx].user || load[idx].sys || load[idx].idle);
	    if(hasPrev) {
		unsigned long long dUser = (user >= load[idx].user) ? (user - load[idx].user) : 0;
		unsigned long long dSys  = (sys  >= load[idx].sys)  ? (sys  - load[idx].sys)  : 0;
		unsigned long long dIdle = (idle >= load[idx].idle) ? (idle - load[idx].idle) : 0;
		unsigned long long sum = dUser + dSys + dIdle;
		if(sum > 0) {
		    resLoad += r2s(100.0 * (double)(dUser + dSys) / (double)sum) + ";";
		    resSys  += r2s(100.0 * (double)dSys / (double)sum) + ";";
		    resUser += r2s(100.0 * (double)dUser / (double)sum) + ";";
		    resIdle += r2s(100.0 * (double)dIdle / (double)sum) + ";";
		} else {
		    resLoad += ";"; resSys += ";"; resUser += ";"; resIdle += ";";
		}
	    }
	    load[idx] = tval(user, 0, sys, idle);
	}
	if(!resLoad.empty()) {
	    fldAt(fldId("load")).setReserve(resLoad);
	    fldAt(fldId("sys")).setReserve(resSys);
	    fldAt(fldId("user")).setReserve(resUser);
	    fldAt(fldId("idle")).setReserve(resIdle);
	}
    } else {
	FILETIME ftIdle, ftKernel, ftUser;
	if(GetSystemTimes(&ftIdle, &ftKernel, &ftUser)) {
	    if(load.empty()) load.push_back(tval());
	    unsigned long long idle = ((unsigned long long)ftIdle.dwHighDateTime << 32) | ftIdle.dwLowDateTime;
	    unsigned long long kern = ((unsigned long long)ftKernel.dwHighDateTime << 32) | ftKernel.dwLowDateTime;
	    unsigned long long user = ((unsigned long long)ftUser.dwHighDateTime << 32) | ftUser.dwLowDateTime;
	    unsigned long long sys  = (kern > idle) ? (kern - idle) : 0;
	    bool hasPrev = (load[0].user || load[0].sys || load[0].idle);
	    if(hasPrev) {
		unsigned long long dUser = (user >= load[0].user) ? (user - load[0].user) : 0;
		unsigned long long dSys  = (sys  >= load[0].sys)  ? (sys  - load[0].sys)  : 0;
		unsigned long long dIdle = (idle >= load[0].idle) ? (idle - load[0].idle) : 0;
		unsigned long long sum = dUser + dSys + dIdle;
		if(sum > 0) {
		    fldAt(fldId("load")).setReserve(r2s(100.0 * (double)(dUser + dSys) / (double)sum) + ";");
		    fldAt(fldId("sys")).setReserve(r2s(100.0 * (double)dSys / (double)sum) + ";");
		    fldAt(fldId("user")).setReserve(r2s(100.0 * (double)dUser / (double)sum) + ";");
		    fldAt(fldId("idle")).setReserve(r2s(100.0 * (double)dIdle / (double)sum) + ";");
		}
	    }
	    load[0] = tval(user, 0, sys, idle);
	}
    }

    //CPU Model and MHz via Registry + CallNtPowerInformation
    int modelId = -1, mhzId = -1;
    if(!fldPresent("model")) {
	modelId = fldAdd(new TFld("model",trS("Model name"),TFld::String,TFld::NoWrite|TVal::DirRead));
	mhzId = fldAdd(new TFld("MHz",trS("MHz"),TFld::Real,TFld::NoWrite));
    }

    vector<OSCD_PROCESSOR_POWER_INFORMATION> ppi(cpuCnt);
    bool gotPpi = (CallNtPowerInformation(ProcessorInformation, NULL, 0, ppi.data(), (ULONG)(ppi.size() * sizeof(ppi[0]))) == 0);

    string models, MHzs;
    double sumFrq = 0;
    unsigned frqCnt = 0;
    for(unsigned cpuN = 0; cpuN < cpuCnt; ++cpuN) {
	string keyPath = TSYS::strMess("HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\%u", cpuN);
	HKEY hKey = NULL;
	string nameStr;
	DWORD regMhz = 0;
	if(RegOpenKeyExA(HKEY_LOCAL_MACHINE, keyPath.c_str(), 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
	    if(modelId >= 0) {
		char nbuf[256] = {0};
		DWORD nsz = sizeof(nbuf) - 1, tp = 0;
		if(RegQueryValueExA(hKey, "ProcessorNameString", NULL, &tp, (LPBYTE)nbuf, &nsz) == ERROR_SUCCESS)
		    nameStr = sTrm(nbuf);
	    }
	    DWORD msz = sizeof(regMhz), tp = 0;
	    if(RegQueryValueExA(hKey, "~MHz", NULL, &tp, (LPBYTE)&regMhz, &msz) != ERROR_SUCCESS) regMhz = 0;
	    RegCloseKey(hKey);
	}
	if(modelId >= 0) models += nameStr + "\n";

	double curMhz = (gotPpi && ppi[cpuN].CurrentMhz > 0) ? (double)ppi[cpuN].CurrentMhz : (double)regMhz;
	MHzs += r2s(curMhz) + "\n";
	sumFrq += curMhz;
	frqCnt++;
    }
    if(modelId >= 0) fldAt(modelId).setReserve(models);
    if(frqCnt > 0) {
	double avgFrq = sumFrq / frqCnt;
	MHzs += r2s(avgFrq) + "\n";
	if(mhzId >= 0 || (mhzId = fldId("MHz", true)) != fldSize())
	    fldAt(mhzId).setReserve(MHzs);
	if(!SYS_F) SYS_F = (float)avgFrq;
    }
#else
    FILE *f;

    //CPU Load
    if((f=fopen("/proc/stat","r"))) {
	// Initialisation
	if(!fldPresent("load")) {
	    fldAdd(new TFld("load",trS("Load whole, system, user, idle\nIn %"),TFld::Real,TFld::NoWrite));
	    fldAdd(new TFld("sys","",TFld::Real,TFld::NoWrite));
	    fldAdd(new TFld("user","",TFld::Real,TFld::NoWrite));
	    fldAdd(new TFld("idle","",TFld::Real,TFld::NoWrite));
	}

	// Updating
	string resLoad, resSys, resUser, resIdle;
	long long unsigned user, nice, sys, idle, iowait;
	char buf[256];
	for(int n = 0, unit = -1; fgets(buf,sizeof(buf),f) != NULL; ) {
	    if(!isdigit(buf[3]) && (n=sscanf(buf,"cpu %llu %llu %llu %llu %llu\n",&user,&nice,&sys,&idle,&iowait))) unit = -1;
	    else if((n=sscanf(buf,"cpu%d %llu %llu %llu %llu %llu\n",&unit,&user,&nice,&sys,&idle,&iowait))) ;
	    else continue;

	    while(load.size() < (unit+2)) load.push_back(tval());

	    if(n == ((unit<0)?5:6)) idle += iowait;

	    float sum = (user+nice+sys+idle) - (load[unit+1].user+load[unit+1].nice+load[unit+1].sys+load[unit+1].idle);
	    if(sum == 0) continue;

	    resLoad += r2s(100*(float(user+sys+nice-load[unit+1].user-load[unit+1].sys-load[unit+1].nice))/sum) + ";";
	    resSys += r2s(100*(float(sys-load[unit+1].sys))/sum) + ";";
	    resUser += r2s(100*(float(user-load[unit+1].user))/sum) + ";";
	    resIdle += r2s(100*(float(idle-load[unit+1].idle))/sum) + ";";

	    load[unit+1] = tval(user, nice, sys, idle);
	}
	if(fclose(f) != 0) mess_warning(mod->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);

	fldAt(fldId("load")).setReserve(resLoad);
	fldAt(fldId("sys")).setReserve(resSys);
	fldAt(fldId("user")).setReserve(resUser);
	fldAt(fldId("idle")).setReserve(resIdle);
    }

    //CPU Frequency
    if(devChkAccess(0,"scaling_driver")) {
	unsigned cpuCnt = SYS->nCPU();
	int frqDrv = -1, frqGov = -1, frqCur = -1, frqMin = -1, frqMinCur = -1, frqMax = -1, frqMaxCur = -1;

	// Initialisation
	if(!fldPresent("frqDrv")) {
	    bool isWr;

	    frqDrv = fldAdd(new TFld("frqDrv",trS("Frequency: driver"),TFld::String,TFld::NoWrite|TVal::DirRead));

	    if((isWr=devChkAccess(0,"scaling_governor","w")) && (tVl=devRead(0,"scaling_available_governors")) != EVAL_STR)
		tVl = TRegExp("\\s","g").replace(tVl, ";");
	    //  Forcing some governors due to their can be availability, but missing in the list
	    if(tVl.size()) {
		if(tVl.find("powersave") == string::npos) tVl += "powersave;";
		if(tVl.find("ondemand") == string::npos) tVl += "ondemand;";
	    }
	    frqGov = fldAdd(new TFld("frqGov",trS("Frequency: governor"),TFld::String,
				isWr?TVal::DirWrite|TVal::NoSave|TFld::Selectable:TFld::NoWrite,"","","",tVl.c_str()));

	    string scAvFrqs;
	    if((tVl=devRead(0,"scaling_available_frequencies")) != EVAL_STR)
		for(int off = 0; (tVl1=TSYS::strParse(tVl,0," ",&off)).size(); )
		    scAvFrqs += r2s(1e-3*s2r(tVl1)) + ";";

	    if((isWr=devChkAccess(0,"scaling_setspeed","w")) && ((tVl=devRead(0,"scaling_setspeed")) == EVAL_STR || tVl == "<unsupported>"))
		isWr = false;
	    fldAdd(new TFld("frqCur",trS("Frequency: current\nIn MHz"),TFld::Real,
			isWr?(unsigned(TVal::DirWrite|TVal::NoSave)|(scAvFrqs.size()?TFld::Selectable:0)):unsigned(TFld::NoWrite),
			"","","",scAvFrqs.c_str()));

	    if(devChkAccess(0,"cpuinfo_min_freq")) {
		frqMin = fldAdd(new TFld("frqMin",trS("Frequency: minimum, set\nIn MHz"),TFld::Real,TFld::NoWrite|TVal::DirRead));
		if(devChkAccess(0,"scaling_min_freq")) {
		    isWr = devChkAccess(0, "scaling_min_freq", "w");
		    frqMinCur = fldAdd(new TFld("frqMinCur","",TFld::Real,
			isWr?(unsigned(TVal::DirWrite|TVal::NoSave)|(scAvFrqs.size()?TFld::Selectable:0)):unsigned(TFld::NoWrite),
			"","","",scAvFrqs.c_str()));
		}
	    }

	    if(devChkAccess(0,"cpuinfo_max_freq")) {
		frqMax = fldAdd(new TFld("frqMax",trS("Frequency: maximum, set\nIn MHz"),TFld::Real,TFld::NoWrite|TVal::DirRead));
		if(devChkAccess(0,"scaling_max_freq")) {
		    isWr = devChkAccess(0, "scaling_max_freq", "w");
		    frqMaxCur = fldAdd(new TFld("frqMaxCur","",TFld::Real,
			isWr?(unsigned(TVal::DirWrite|TVal::NoSave)|(scAvFrqs.size()?TFld::Selectable:0)):unsigned(TFld::NoWrite),
			"","","",scAvFrqs.c_str()));
		}
	    }
	}

	// Global updating once
	if(frqDrv >= 0) {
	    tVl = "";
	    for(unsigned cpuN = 0; cpuN < cpuCnt; ++cpuN)
		tVl += devRead(cpuN,"scaling_driver") + "\n";
	    fldAt(frqDrv).setReserve(tVl);
	}
	if(frqMin >= 0) {
	    tVl = "";
	    for(unsigned cpuN = 0; cpuN < cpuCnt; ++cpuN)
		tVl += devRead(cpuN,"cpuinfo_min_freq") + "\n";
	    fldAt(frqMin).setReserve(tVl);
	}
	if(frqMax >= 0) {
	    tVl = "";
	    for(unsigned cpuN = 0; cpuN < cpuCnt; ++cpuN)
		tVl += devRead(cpuN,"cpuinfo_max_freq") + "\n";
	    fldAt(frqMax).setReserve(tVl);
	}
	// ... at connections - presence the Data Sources
	if((frqGov >= 0 || (frqGov=fldId("frqGov",true)) != fldSize()) && contN() && cntr) {
	    tVl = "";
	    for(unsigned cpuN = 0; cpuN < cpuCnt; ++cpuN)
		tVl += devRead(cpuN,"scaling_governor") + "\n";
	    fldAt(frqGov).setReserve(tVl);
	}
	if((frqMinCur >= 0 || (frqMinCur=fldId("frqMinCur",true)) != fldSize()) && contN() && cntr) {
	    tVl = "";
	    for(unsigned cpuN = 0; cpuN < cpuCnt; ++cpuN)
		tVl += devRead(cpuN,"scaling_min_freq") + "\n";
	    fldAt(frqMinCur).setReserve(tVl);
	}
	if((frqMaxCur >= 0 || (frqMaxCur=fldId("frqMaxCur",true)) != fldSize()) && contN() && cntr) {
	    tVl = "";
	    for(unsigned cpuN = 0; cpuN < cpuCnt; ++cpuN)
		tVl += devRead(cpuN,"scaling_max_freq") + "\n";
	    fldAt(frqMaxCur).setReserve(tVl);
	}
	// ... constantly
	if(frqCur >= 0 || (frqCur=fldId("frqCur",true)) != fldSize()) {
	    tVl = "";
	    float sumFrq = 0;
	    for(unsigned cpuN = 0; cpuN < cpuCnt; ++cpuN) {
		tVl1 = devRead(cpuN,"scaling_cur_freq");
		tVl += tVl1 + "\n";
		sumFrq += s2r(tVl1);
	    }
	    tVl += r2s(sumFrq/cpuCnt) + "\n";

	    fldAt(frqCur).setReserve(tVl);

	    if(!SYS_F) SYS_F = 1e-3*sumFrq/cpuCnt;
	}
    }

    //CPU Information from /proc/cpuinfo
    if((f=fopen("/proc/cpuinfo","r"))) {
	char buf[255], sval[100];
	int unit = 0;
	float fval;
	string ComModel, models, MHzs, BogoMIPSs;
	int model = -1, MHz = -1, BogoMIPS = -1;

	while(fgets(buf,sizeof(buf),f) != NULL) {
	    if(sscanf(buf,"Processor : %[^\n]\n",sval))		ComModel = sval;
	    else if(sscanf(buf,"processor : %d\n",&unit)) ;
	    else if(sscanf(buf,"model name : %[^\n]",sval))	models += string(sval) + "\n";
	    else if(sscanf(buf,"cpu MHz : %f\n",&fval))		MHzs += r2s(fval) + "\n";
	    else if(sscanf(buf,"bogomips : %f\n",&fval) || sscanf(buf,"BogoMIPS : %f\n",&fval))
		BogoMIPSs += r2s(fval) + "\n";
	}
	if(fclose(f) != 0) mess_warning(mod->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);

	// Initialisation
	if(!fldPresent("model")) {
	    model = fldAdd(new TFld("model",trS("Model name"),TFld::String,TFld::NoWrite|TVal::DirRead));
	    if(MHzs.size()) MHz = fldAdd(new TFld("MHz",trS("MHz"),TFld::Real,TFld::NoWrite));
	    if(BogoMIPSs.size()) BogoMIPS = fldAdd(new TFld("BogoMIPS",trS("BogoMIPS"),TFld::Real,TFld::NoWrite|TVal::DirRead));
	}

	// Global updating once
	if(model >= 0) {
	    if(models.empty() && ComModel.size())
		for(int iU = 0; iU <= unit; ++iU) models += ComModel + "\n";
	    fldAt(model).setReserve(models);
	}
	// ... at connections - presence the Data Sources
	if((BogoMIPS >= 0 || (BogoMIPS=fldId("BogoMIPS",true)) != fldSize()) && contN())
	    fldAt(BogoMIPS).setReserve(BogoMIPSs);
	// ... constantly
	if(MHz >= 0 || (MHz=fldId("MHz",true)) != fldSize()) {
	    int cpuCnt = 0;
	    float sumFrq = 0;
	    for(int off = 0; (tVl=TSYS::strLine(MHzs,0,&off)).size(); ++cpuCnt)
		sumFrq += s2r(tVl);
	    MHzs += r2s(sumFrq/cpuCnt) + "\n";
	    fldAt(MHz).setReserve(MHzs);

	    if(!SYS_F) SYS_F = sumFrq/cpuCnt;
	}
    }
#endif

#if defined (__i386__) || defined (__x86_64__)
    //RDTSC of x86
    int rdtscID = -1;
    if(!fldPresent("rdtsc")) {
	rdtsc = rdtscTm = 0;
	rdtscID = fldAdd(new TFld("rdtsc",trS("MHz at rdtsc"),TFld::Real,TFld::NoWrite));
    }

    if(rdtscID >= 0 || (rdtscID=fldId("rdtsc",true)) != fldSize()) {
	unsigned int cntl, cnth;
	asm volatile("rdtsc; movl %%eax,%0; movl %%edx,%1;":"=r"(cntl),"=r"(cnth)::"%eax","%edx");

	int64_t rdtsc_ = ((uint64_t)cnth<<32)+cntl;
	time_t  rdtscTm_ = time(NULL);
	if(rdtsc && rdtscTm_ > rdtscTm) fldAt(rdtscID).setReserve((tVl=r2s(1e-6*double(rdtsc_-rdtsc)/(rdtscTm_-rdtscTm))));
	rdtsc = rdtsc_; rdtscTm = rdtscTm_;

	if(!SYS_F) SYS_F = s2ll(tVl);
    }
#endif

    //Writing SYS_F to SYS
    if(SYS_F) SYS->setSysClk(SYS_F);
}

void CPU::getVal( TMdPrm *prm )
{
    string trg = prm->cfg("SUBT").getS();

    ResAlloc res(mRes, false);

    string tVl;
    int cpuN = s2i(trg);
    AutoHD<TVal> vO;
    if(!(vO=prm->vlAt("load",true)).freeStat())
	vO.at().setS(TSYS::strParse(vO.at().fld().reserve(),(trg=="gen")?0:cpuN+1,";"), 0, true);
    if(!(vO=prm->vlAt("sys",true)).freeStat())
	vO.at().setS(TSYS::strParse(vO.at().fld().reserve(),(trg=="gen")?0:cpuN+1,";"), 0, true);
    if(!(vO=prm->vlAt("user",true)).freeStat())
	vO.at().setS(TSYS::strParse(vO.at().fld().reserve(),(trg=="gen")?0:cpuN+1,";"), 0, true);
    if(!(vO=prm->vlAt("idle",true)).freeStat())
	vO.at().setS(TSYS::strParse(vO.at().fld().reserve(),(trg=="gen")?0:cpuN+1,";"), 0, true);

    if(!(vO=prm->vlAt("MHz",true)).freeStat())
	vO.at().setS(TSYS::strLine(vO.at().fld().reserve(),cpuN), 0, true);
    if(!(vO=prm->vlAt("rdtsc",true)).freeStat())
	vO.at().setS(vO.at().fld().reserve(), 0, true);

    if(prm->vlPresent("frqDrv")) {
	if(!(vO=prm->vlAt("frqCur",true)).freeStat())
	    vO.at().setR(s2r(TSYS::strLine(vO.at().fld().reserve(),(trg=="gen")?SYS->nCPU():cpuN))/1000, 0, true);
	if(!(vO=prm->vlAt("frqGov",true)).freeStat())
	    vO.at().setS(TSYS::strLine(vO.at().fld().reserve(),cpuN), 0, true);
	if(!(vO=prm->vlAt("frqMinCur",true)).freeStat())
	    vO.at().setR(((tVl=TSYS::strLine(vO.at().fld().reserve(),cpuN)) != EVAL_STR) ? s2r(tVl)/1000 : EVAL_REAL, 0, true);
	if(!(vO=prm->vlAt("frqMaxCur",true)).freeStat())
	    vO.at().setR(((tVl=TSYS::strLine(vO.at().fld().reserve(),cpuN)) != EVAL_STR) ? s2r(tVl)/1000 : EVAL_REAL, 0, true);
    }

    //Device error
    /*if(devOK) prm->daErr = "";
    else if(!prm->daErr.getVal().size()) {
	prm->setEval();
	prm->daErr = _("10:Device is not available.");
    }*/
}

void CPU::vlGet( TMdPrm *prm, TVal &val )
{
    string tVl;
    int cpuN = s2i(prm->cfg("SUBT").getS());

    ResAlloc res(mRes, false);

    if(val.name() == "frqMin" || val.name() == "frqMax")
	val.setR(((tVl=TSYS::strLine(val.fld().reserve(),cpuN)) != EVAL_STR) ? s2r(tVl)/1000 : EVAL_REAL, 0, true);
    else val.setS(TSYS::strLine(val.fld().reserve(),cpuN), 0, true);
}

void CPU::vlSet( TMdPrm *prm, TVal &vo, const TVariant &vl, const TVariant &pvl )
{
#ifndef _WIN32
    FILE *f = NULL;
    string trg = prm->cfg("SUBT").getS();

    for(int cpuN = s2i(trg), iCp = cpuN; iCp <= ((trg=="gen")?SYS->nCPU()-1:cpuN); ++iCp) {
	if(vo.name() == "frqGov" && (f=fopen(TSYS::strMess("/sys/devices/system/cpu/cpu%d/cpufreq/scaling_governor",iCp).c_str(),"w")))
	    fputs(vl.getS().c_str(), f);
	else if((vo.name() == "frqCur" && (f=fopen(TSYS::strMess("/sys/devices/system/cpu/cpu%d/cpufreq/scaling_setspeed",iCp).c_str(),"w"))) ||
		(vo.name() == "frqMinCur" && (f=fopen(TSYS::strMess("/sys/devices/system/cpu/cpu%d/cpufreq/scaling_min_freq",iCp).c_str(),"w"))) ||
		(vo.name() == "frqMaxCur" && (f=fopen(TSYS::strMess("/sys/devices/system/cpu/cpu%d/cpufreq/scaling_max_freq",iCp).c_str(),"w"))))
	    fputs(i2s(vl.getR()*1000).c_str(), f);

	if(f && fclose(f) != 0) mess_warning(prm->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);
    }
#endif
}

void CPU::dList( vector<string> &list, TMdPrm *prm )
{
    unsigned cpuCnt = SYS->nCPU();
    for(unsigned nCPU = 0; cpuCnt > 1 && nCPU < cpuCnt; ++nCPU)
	list.push_back(i2s(nCPU));
    list.push_back(string("gen")+SEP_SUBID+";"+_("General"));
}

bool CPU::devChkAccess( int cpuN, const string &file, const string &acs )
{
#ifdef _WIN32
    return false;
#else
    FILE *f = fopen(TSYS::strMess("/sys/devices/system/cpu/cpu%d/cpufreq/%s",cpuN,file.c_str()).c_str(), acs.c_str());
    bool rez = f;
    if(f && fclose(f) != 0) mess_warning(mod->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);

    return rez;
#endif
}

string CPU::devRead( int cpuN, const string &file )
{
#ifdef _WIN32
    return EVAL_STR;
#else
    char buf[256];

    FILE *f = fopen(TSYS::strMess("/sys/devices/system/cpu/cpu%d/cpufreq/%s",cpuN,file.c_str()).c_str(), "r");
    string rez = (f && fgets(buf,sizeof(buf),f) != NULL) ? TSYS::strLine(buf,0) : EVAL_STR;
    if(f && fclose(f) != 0) mess_warning(mod->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);

    return rez;
#endif
}
