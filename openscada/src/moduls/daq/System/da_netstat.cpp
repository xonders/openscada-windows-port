
//OpenSCADA module DAQ.System file: da_netstat.cpp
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
# if !defined(_WIN32_WINNT) || _WIN32_WINNT < 0x0600
#  undef _WIN32_WINNT
#  define _WIN32_WINNT 0x0600
# endif
# include <winsock2.h>
# include <ws2tcpip.h>
# include <iphlpapi.h>
# include <netioapi.h>
#else
# include <sys/ioctl.h>
#endif
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

#include <tsys.h>

#include "os_contr.h"
#include "da_netstat.h"

using namespace SystemCntr;

#ifdef _WIN32
static inline string nsWideToUtf8( const WCHAR *ws )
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
//* HddStat                                       *
//*************************************************
NetStat::NetStat( )
{
    fldAdd(new TFld("rcv",trS("Received (B)"),TFld::Real,TFld::NoWrite));
    fldAdd(new TFld("rcvSp",trS("Receive speed (B/s)"),TFld::Real,TFld::NoWrite));
    fldAdd(new TFld("trns",trS("Transmitted (B)"),TFld::Real,TFld::NoWrite));
    fldAdd(new TFld("trnsSp",trS("Transmit speed (B/s)"),TFld::Real,TFld::NoWrite));
}

NetStat::~NetStat( )	{ }

void NetStat::getVal( TMdPrm *prm )
{
    double rcvVl = 0, trnsVl = 0;
    bool devOK = false;

    string dev = prm->cfg("SUBT").getS();
#ifdef _WIN32
    NET_IFINDEX ifIdx = 0;
    if(dev.compare(0, 3, "if_") == 0) ifIdx = (NET_IFINDEX)s2i(dev.substr(3));
    else ifIdx = (NET_IFINDEX)s2i(dev);
    if(ifIdx > 0) {
	MIB_IF_ROW2 row;
	memset(&row, 0, sizeof(row));
	row.InterfaceIndex = ifIdx;
	if(GetIfEntry2(&row) == NO_ERROR) {
	    rcvVl = (double)row.InOctets;
	    trnsVl = (double)row.OutOctets;
	    devOK = true;
	}
    }
#else
    unsigned long rcv, trns;
    char sc_pat[50] = "",
	 buf[256] = "";
    FILE *f = fopen("/proc/net/dev","r");
    if(f) {
	snprintf(sc_pat,sizeof(sc_pat)," %s %%lu %%*d %%*d %%*d %%*d %%*d %%*d %%*d %%lu",dev.c_str());
	while(fgets(buf,sizeof(buf),f) != NULL) {
	    for(unsigned i = 0; i < sizeof(buf); i++)
		if(buf[i] == ':') buf[i] = ' ';
	    if(!sscanf(buf,sc_pat,&rcv,&trns)) continue;
	    rcvVl = rcv;
	    trnsVl = trns;
	    devOK = true;
	    break;
	}
	if(fclose(f) != 0)
	    mess_warning(prm->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);
    }
#endif

    if(devOK) {
	prm->daErr = "";
	double lstVl = prm->vlAt("rcv").at().getR(0, true);
	prm->vlAt("rcvSp").at().setR((lstVl != EVAL_REAL && rcvVl > lstVl) ?
		1e6*(rcvVl-lstVl)/vmax(1,TSYS::curTime()-prm->vlAt("rcv").at().time()) : 0, 0, true);
	lstVl = prm->vlAt("trns").at().getR(0, true);
	prm->vlAt("trnsSp").at().setR((lstVl != EVAL_REAL && trnsVl > lstVl) ?
		1e6*(trnsVl-lstVl)/vmax(1,TSYS::curTime()-prm->vlAt("trns").at().time()) : 0, 0, true);

	prm->vlAt("rcv").at().setR(rcvVl,0,true);
	prm->vlAt("trns").at().setR(trnsVl,0,true);
    }
    else if(!prm->daErr.getVal().size()) {
	prm->setEval();
	prm->daErr = _("10:Device is not available.");
    }
}

void NetStat::dList( vector<string> &list, TMdPrm *prm )
{
#ifdef _WIN32
    PMIB_IF_TABLE2 tbl = NULL;
    if(GetIfTable2(&tbl) != NO_ERROR || !tbl) return;
    for(ULONG i = 0; i < tbl->NumEntries; ++i) {
	const MIB_IF_ROW2 &row = tbl->Table[i];
	if(row.InterfaceAndOperStatusFlags.FilterInterface) continue;
	if(row.Type != IF_TYPE_ETHERNET_CSMACD &&
	   row.Type != IF_TYPE_IEEE80211 &&
	   row.Type != IF_TYPE_SOFTWARE_LOOPBACK &&
	   row.Type != IF_TYPE_TUNNEL &&
	   row.Type != IF_TYPE_PPP)
	    continue;
	if(row.OperStatus != IfOperStatusUp && row.InOctets == 0 && row.OutOctets == 0)
	    continue;
	string nm = nsWideToUtf8(row.Alias);
	if(nm.empty()) nm = nsWideToUtf8(row.Description);
	for(size_t k = 0; k < nm.size(); ++k)
	    if(nm[k] == ';') nm[k] = ' ';
	list.push_back(string("if_") + i2s((int)row.InterfaceIndex) + ";" + (nm.empty() ? i2s((int)row.InterfaceIndex) : nm));
    }
    FreeMibTable(tbl);
#else
    long unsigned int rcv, trns;
    char name[11] = "",
	 buf[256] = "";

    FILE *f = fopen("/proc/net/dev","r");
    while(f && fgets(buf,sizeof(buf),f) != NULL) {
	for(unsigned i = 0; i < sizeof(buf); i++)
	    if(buf[i] == ':') buf[i] = ' ';
	if(sscanf(buf,"%10s %lu %*d %*d %*d %*d %*d %*d %*d %lu",name,&rcv,&trns) != 3) continue;
	list.push_back(name);
    }
    if(f && fclose(f) != 0)
	mess_warning(mod->nodePath().c_str(), _("Closing the file %p error '%s (%d)'!"), f, strerror(errno), errno);
#endif
}
