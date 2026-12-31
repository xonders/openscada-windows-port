
//OpenSCADA module DAQ.System file: da_hddstat.cpp
/***************************************************************************
 *   Copyright (C) 2005-2023 by Roman Savochenko, <roman@oscada.org>       *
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
# include <winioctl.h>
#else
# include <sys/ioctl.h>
#endif
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>

#include <tsys.h>

#include "os_contr.h"
#include "da_hddstat.h"

#define SCSI_MAJOR 8

using namespace SystemCntr;

#ifdef _WIN32
static bool win32DiskPerf( const string &devPath, double &rdBytes, double &wrBytes )
{
    HANDLE h = CreateFileA(devPath.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if(h == INVALID_HANDLE_VALUE) return false;
    DISK_PERFORMANCE dp;
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_DISK_PERFORMANCE, NULL, 0, &dp, sizeof(dp), &ret, NULL);
    CloseHandle(h);
    if(!ok || ret < sizeof(DISK_PERFORMANCE)) return false;
    rdBytes = (double)dp.BytesRead.QuadPart;
    wrBytes = (double)dp.BytesWritten.QuadPart;
    return true;
}
#endif

//*************************************************
//* HddStat                                       *
//*************************************************
HddStat::HddStat( )
{
    fldAdd(new TFld("rd",trS("Read (B)"),TFld::Real,TFld::NoWrite));
    fldAdd(new TFld("rdSp",trS("Read speed (B/s)"),TFld::Real,TFld::NoWrite));
    fldAdd(new TFld("wr",trS("Write (B)"),TFld::Real,TFld::NoWrite));
    fldAdd(new TFld("wrSp",trS("Write speed (B/s)"),TFld::Real,TFld::NoWrite));
}

HddStat::~HddStat( )	{ }

void HddStat::getVal( TMdPrm *prm )
{
    double rdVl = 0, wrVl = 0;
    bool devOK = false;

    string dev = prm->cfg("SUBT").getS();
#ifdef _WIN32
    if(!dev.empty()) {
	string devPath;
	if(dev.size() == 1 && isalpha((unsigned char)dev[0]))
	    devPath = string("\\\\.\\") + dev[0] + ":";
	else if(dev.size() == 2 && isalpha((unsigned char)dev[0]) && dev[1] == ':')
	    devPath = string("\\\\.\\") + dev;
	else
	    devPath = string("\\\\.\\") + dev;
	devOK = win32DiskPerf(devPath, rdVl, wrVl);
    }
#else
    unsigned long rd, rd1, wr, wr1;
    char sc_pat[50], buf[256];
    FILE *f = NULL;

    if((f=fopen("/proc/diskstats","r"))) {
	//major minor name rio rmerge rsect ruse wio wmerge wsect wuse running use aveq
	//--or for a partition--
	//major minor name rio rsect wio wsect
	snprintf(sc_pat, sizeof(sc_pat), "%%*d %%*d %s %%*d %%lu %%lu %%lu %%*d %%*d %%lu", dev.c_str());
	for(int n; fgets(buf,sizeof(buf),f) != NULL; ) {
	    if(!(n=sscanf(buf,sc_pat,&rd,&rd1,&wr,&wr1))) continue;
	    if(n == 4)	{ rd = rd1; wr = wr1; }
	    rdVl = (double)rd*512;
	    wrVl = (double)wr*512;
	    devOK = true;
	    break;
	}
	if(fclose(f) != 0)
	    mess_warning(prm->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);
    }
    if(!devOK && (f=fopen("/proc/partitions","r"))) {
	//major minor #blocks name rio rmerge rsect ruse wio wmerge wsect wuse running use aveq
	snprintf(sc_pat,sizeof(sc_pat),"%%*d %%*d %%*d %s %%*d %%*d %%lu %%*d %%*d %%*d %%lu",dev.c_str());
	while(fgets(buf,sizeof(buf),f) != NULL)
	    if(sscanf(buf,sc_pat,&rd,&wr) == 2) {
		rdVl = (double)rd*512;
		wrVl = (double)wr*512;
		devOK = true;
		break;
	    }
	if(fclose(f) != 0)
	    mess_warning(prm->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);
    }
#endif

    if(devOK) {
	prm->daErr = "";
	double lstVl = prm->vlAt("rd").at().getR(0, true);
	prm->vlAt("rdSp").at().setR((lstVl != EVAL_REAL && rdVl > lstVl) ?
		1e6*(rdVl-lstVl)/vmax(1,TSYS::curTime()-prm->vlAt("rd").at().time()) : 0, 0, true);
	lstVl = prm->vlAt("wr").at().getR(0, true);
	prm->vlAt("wrSp").at().setR((lstVl != EVAL_REAL && wrVl > lstVl) ?
		1e6*(wrVl-lstVl)/vmax(1,TSYS::curTime()-prm->vlAt("wr").at().time()) : 0, 0, true);

	prm->vlAt("rd").at().setR(rdVl, 0, true);
	prm->vlAt("wr").at().setR(wrVl, 0, true);
    }
    else if(!prm->daErr.getVal().size()) {
	prm->setEval();
	prm->daErr = _("10:Device is not available.");
    }
}

void HddStat::dList( vector<string> &list, TMdPrm *prm )
{
#ifdef _WIN32
    char buf[512] = {0};
    DWORD len = GetLogicalDriveStringsA(sizeof(buf) - 1, buf);
    double rd = 0, wr = 0;
    for(const char *drv = buf; len > 0 && *drv; drv += strlen(drv) + 1) {
	if(GetDriveTypeA(drv) != DRIVE_FIXED) continue;
	string dPath = string("\\\\.\\") + drv[0] + ":";
	if(win32DiskPerf(dPath, rd, wr))
	    list.push_back(string(1, drv[0]) + ";" + string(1, drv[0]) + ":");
    }
    for(int i = 0; i < 16; ++i) {
	string pd = string("PhysicalDrive") + i2s(i);
	if(win32DiskPerf("\\\\.\\" + pd, rd, wr))
	    list.push_back(pd);
    }
#else
    int major, minor;
    char name[11];
    char buf[256];

    FILE *f = fopen("/proc/partitions","r");
    while(f && fgets(buf,sizeof(buf),f) != NULL) {
	if(sscanf(buf,"%d %d %*d %10s",&major,&minor,name) != 3) continue;
	//if(!part && ((major != SCSI_MAJOR && minor != 0) || (major == SCSI_MAJOR && (minor%16)) || !strncmp(name,"md",2)))
	//    continue;
	list.push_back(name);
    }
    if(f && fclose(f) != 0) mess_warning(mod->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);
#endif
}
