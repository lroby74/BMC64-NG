//
// usbstandardhub.cpp
//
// Circle - A C++ bare metal environment for Raspberry Pi
// Copyright (C) 2014-2021  R. Stange <rsta2@o2online.de>
// 
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
#include <circle/usb/usbstandardhub.h>
#include <circle/usb/usbdevicefactory.h>
#include <circle/usb/xhciusbdevice.h>
#include <circle/devicenameservice.h>
#include <circle/logger.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <circle/macros.h>
#include <circle/koptions.h>
#include <circle/debug.h>
#include <circle/macros.h>
#include <assert.h>

CNumberPool CUSBStandardHub::s_DeviceNumberPool (1);

static const char FromHub[] = "usbhub";
static const char DevicePrefix[] = "uhub";

CUSBStandardHub::CUSBStandardHub (CUSBFunction *pFunction)
:	CUSBFunction (pFunction),
	m_pHubDesc (0),
	m_pInterruptEndpoint (0),
	m_pStatusChangeBuffer (0),
	m_nPorts (0),
	m_bPowerIsOn (FALSE)
#if RASPPI >= 4
	, m_pHubInfo (0)
#endif
	, m_nDeviceNumber (0)		// not assigned
{
	m_nErrorCount = 0;
	m_nLastErrorTicksHZ = 0;

	for (unsigned nPort = 0; nPort < USB_HUB_MAX_PORTS; nPort++)
	{
		m_nOverCurrent[nPort] = 0;
		m_nOverCurrentHZ[nPort] = 0;
		m_pDevice[nPort] = 0;
		m_pStatus[nPort] = 0;
		m_bPortConfigured[nPort] = FALSE;
		m_bPortPowerCycled[nPort] = FALSE;
	}
}

CUSBStandardHub::~CUSBStandardHub (void)
{
	GetHost ()->ForgetHub (this);

	if (m_nDeviceNumber != 0)
	{
		CDeviceNameService::Get ()->RemoveDevice (DevicePrefix, m_nDeviceNumber, FALSE);

		s_DeviceNumberPool.FreeNumber (m_nDeviceNumber);
	}

#if RASPPI >= 4
	delete m_pHubInfo;
	m_pHubInfo = 0;
#endif

	for (unsigned nPort = 0; nPort < m_nPorts; nPort++)
	{
		delete m_pStatus[nPort];
		m_pStatus[nPort] = 0;
		
		delete m_pDevice[nPort];
		m_pDevice[nPort] = 0;
	}

	m_nPorts = 0;

	delete [] m_pStatusChangeBuffer;
	m_pStatusChangeBuffer = 0;

	delete m_pInterruptEndpoint;
	m_pInterruptEndpoint = 0;

	delete m_pHubDesc;
	m_pHubDesc = 0;
}

boolean CUSBStandardHub::Initialize (void)
{
	if (!CUSBFunction::Initialize ())
	{
		return FALSE;
	}

	assert (m_pHubDesc == 0);
	m_pHubDesc = new TUSBHubDescriptor;
	assert (m_pHubDesc != 0);

	if (GetHost ()->GetDescriptor (GetEndpoint0 (),
					DESCRIPTOR_HUB, DESCRIPTOR_INDEX_DEFAULT,
					m_pHubDesc, sizeof *m_pHubDesc,
					REQUEST_IN | REQUEST_CLASS)
	   != (int) sizeof *m_pHubDesc)
	{
		CLogger::Get ()->Write (FromHub, LogError, "Cannot get hub descriptor");

		delete m_pHubDesc;
		m_pHubDesc = 0;

		return FALSE;
	}

#ifndef NDEBUG
	//debug_hexdump (m_pHubDesc, sizeof *m_pHubDesc, FromHub);
#endif

	m_nPorts = m_pHubDesc->bNbrPorts;
	if (   m_nPorts > USB_HUB_MAX_PORTS
	    || m_nPorts == 0)
	{
		CLogger::Get ()->Write (FromHub, LogError, "Too many ports (%u)", m_nPorts);

		m_nPorts = 0;

		delete m_pHubDesc;
		m_pHubDesc = 0;

		return FALSE;
	}

#if RASPPI >= 4
	m_pHubInfo = new TUSBHubInfo;
	assert (m_pHubInfo != 0);

	m_pHubInfo->NumberOfPorts = m_nPorts;
	m_pHubInfo->HasMultipleTTs = GetInterfaceProtocol () == 2;
	m_pHubInfo->TTThinkTime = HUB_TT_THINK_TIME (m_pHubDesc->wHubCharacteristics);

	if (!GetDevice ()->EnableHubFunction ())
	{
		return FALSE;
	}
#endif

	return TRUE;
}

boolean CUSBStandardHub::Configure (void)
{
	if (GetNumEndpoints () != 1)
	{
		ConfigurationError (FromHub);

		return FALSE;
	}
	
	const TUSBEndpointDescriptor *pEndpointDesc =
		(TUSBEndpointDescriptor *) GetDescriptor (DESCRIPTOR_ENDPOINT);
	if (   pEndpointDesc == 0
	    || (pEndpointDesc->bEndpointAddress & 0x80) != 0x80		// input EP
	    || (pEndpointDesc->bmAttributes     & 0x3F) != 0x03)	// interrupt EP
	{
		ConfigurationError (FromHub);

		return FALSE;
	}

	m_pInterruptEndpoint = new CUSBEndpoint (GetDevice (), pEndpointDesc);
	assert (m_pInterruptEndpoint != 0);

	if (!CUSBFunction::Configure ())
	{
		CLogger::Get ()->Write (FromHub, LogError, "Cannot set interface");

		return FALSE;
	}

	m_nDeviceNumber = s_DeviceNumberPool.AllocateNumber (TRUE, FromHub);
	CDeviceNameService::Get ()->AddDevice (DevicePrefix, m_nDeviceNumber, this, FALSE);

	if (!EnumeratePorts ())
	{
		CLogger::Get ()->Write (FromHub, LogError, "Port enumeration failed");

		return FALSE;
	}

	if (   GetHost ()->IsPlugAndPlay ()
	    && !StartStatusChangeRequest ())
	{
		CLogger::Get ()->Write (FromHub, LogError, "Cannot start request");

		return FALSE;
	}

	return TRUE;
}

boolean CUSBStandardHub::ReScanDevices (void)
{
	return EnumeratePorts ();
}

boolean CUSBStandardHub::RemoveDeviceAt (unsigned nPortIndex)
{
	assert (nPortIndex < m_nPorts);
	DisablePort (nPortIndex);
	m_bPortConfigured[nPortIndex] = FALSE;

	delete m_pDevice[nPortIndex];
	m_pDevice[nPortIndex] = 0;

	return TRUE;
}

unsigned CUSBStandardHub::PowerOffAllPorts (void)
{
	unsigned nCount = 0;

	for (unsigned nPort = 0; nPort < m_nPorts; nPort++)
	{
		if (GetHost ()->ControlMessage (GetEndpoint0 (),
						REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
						CLEAR_FEATURE, PORT_POWER, nPort+1, 0, 0) >= 0)
		{
			nCount++;
		}
	}

	return nCount;
}

boolean CUSBStandardHub::DisablePort (unsigned nPortIndex)
{
	assert (nPortIndex < m_nPorts);

	if (GetHost ()->ControlMessage (GetEndpoint0 (),
					REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
					CLEAR_FEATURE, PORT_ENABLE, nPortIndex+1, 0, 0) < 0)
	{
		CLogger::Get ()->Write (FromHub, LogError, "Cannot disable port %u", nPortIndex+1);

		return FALSE;
	}

	m_bPortConfigured[nPortIndex] = FALSE;

	return TRUE;
}

#if RASPPI >= 4

const TUSBHubInfo *CUSBStandardHub::GetHubInfo (void) const
{
	return m_pHubInfo;
}

#endif

boolean CUSBStandardHub::EnumeratePorts (void)
{
	CUSBHostController *pHost = GetHost ();
	assert (pHost != 0);
	
	CUSBEndpoint *pEndpoint0 = GetEndpoint0 ();
	assert (pEndpoint0 != 0);

	assert (m_nPorts > 0);

	if (!m_bPowerIsOn)
	{
		// first power on all ports
		for (unsigned nPort = 0; nPort < m_nPorts; nPort++)
		{
			if (pHost->ControlMessage (pEndpoint0,
				REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				SET_FEATURE, PORT_POWER, nPort+1, 0, 0) < 0)
			{
				CLogger::Get ()->Write (FromHub, LogError,
							"Cannot power port %u", nPort+1);

				return FALSE;
			}
		}

		m_bPowerIsOn = TRUE;

		// m_pHubDesc->bPwrOn2PwrGood delay seems to be not enough for some devices,


		const unsigned nMsDelay = 510;
		CTimer::Get ()->MsDelay (nMsDelay);
	}

	// now detect devices, reset and initialize them
	for (unsigned nPort = 0; nPort < m_nPorts; nPort++)
	{
		if (m_pDevice[nPort] != 0)
		{
			m_pDevice[nPort]->ReScanDevices ();

			continue;
		}

		if (m_pStatus[nPort] == 0)
		{
			m_pStatus[nPort] = new TUSBPortStatus;
			assert (m_pStatus[nPort] != 0);
		}

		if (pHost->ControlMessage (pEndpoint0,
			REQUEST_IN | REQUEST_CLASS | REQUEST_TO_OTHER,
			GET_STATUS, 0, nPort+1, m_pStatus[nPort], 4) != 4)
		{
			CLogger::Get ()->Write (FromHub, LogError,
						"Cannot get status of port %u", nPort+1);
		
			continue;
		}

		if (!(m_pStatus[nPort]->wPortStatus & PORT_POWER__MASK))
		{


			PowerOnPort (nPort);

			continue;
		}
		if (!(m_pStatus[nPort]->wPortStatus & PORT_CONNECTION__MASK))
		{
			continue;
		}

		unsigned nTry = 1;
	Retry:
		if (pHost->ControlMessage (pEndpoint0,
			REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
			SET_FEATURE, PORT_RESET, nPort+1, 0, 0) < 0)
		{
			CLogger::Get ()->Write (FromHub, LogError, "Cannot reset port %u", nPort+1);

			continue;
		}

		CTimer::Get ()->MsDelay (100);
		
		if (pHost->ControlMessage (pEndpoint0,
			REQUEST_IN | REQUEST_CLASS | REQUEST_TO_OTHER,
			GET_STATUS, 0, nPort+1, m_pStatus[nPort], 4) != 4)
		{
			continue;
		}

		//CLogger::Get ()->Write (FromHub, LogDebug, "Port %u status is 0x%04X", nPort+1, (unsigned) m_pStatus[nPort]->wPortStatus);
		
		if (!(m_pStatus[nPort]->wPortStatus & PORT_ENABLE__MASK))
		{
			CLogger::Get ()->Write (FromHub, LogError,
						"Port %u is not enabled", nPort+1);

			if (RetryPort (nPort, &nTry))
			{
				goto Retry;
			}

			continue;
		}

		// check for over-current
		if (m_pStatus[nPort]->wPortStatus & PORT_OVER_CURRENT__MASK)
		{
			pHost->ControlMessage (pEndpoint0,
				REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				CLEAR_FEATURE, PORT_POWER, nPort+1, 0, 0);

			CLogger::Get ()->Write (FromHub, LogError,
						"Over-current condition on port %u", nPort+1);

			CountOverCurrent (nPort);

			continue;
		}

		TUSBSpeed Speed = USBSpeedUnknown;
		if (m_pStatus[nPort]->wPortStatus & PORT_LOW_SPEED__MASK)
		{
			Speed = USBSpeedLow;
		}
		else if (   m_pStatus[nPort]->wPortStatus & PORT_HIGH_SPEED__MASK
			 && GetDevice ()->GetSpeed () >= USBSpeedHigh)
		{
			Speed = USBSpeedHigh;
		}
		else
		{
			Speed = USBSpeedFull;
		}

		assert (m_pDevice[nPort] == 0);
#if RASPPI <= 3
		m_pDevice[nPort] = new CUSBDevice (pHost, Speed, this, nPort);
#else
		m_pDevice[nPort] = new CXHCIUSBDevice ((CXHCIDevice *) pHost, Speed, this, nPort);
#endif
		assert (m_pDevice[nPort] != 0);

		if (!m_pDevice[nPort]->Initialize ())
		{
			delete m_pDevice[nPort];
			m_pDevice[nPort] = 0;

			if (RetryPort (nPort, &nTry))
			{
				goto Retry;
			}

			continue;
		}

		m_bPortPowerCycled[nPort] = FALSE;
	}

	// now configure devices
	for (unsigned nPort = 0; nPort < m_nPorts; nPort++)
	{
		if (m_pDevice[nPort] == 0)
		{
			continue;
		}

		if (m_bPortConfigured[nPort])
		{
			continue;
		}

		if (!m_pDevice[nPort]->Configure ())
		{
			CLogger::Get ()->Write (FromHub, LogWarning,
						"Port %u: Cannot configure device", nPort+1);

			delete m_pDevice[nPort];
			m_pDevice[nPort] = 0;

			continue;
		}

		// Leave failed configurations eligible for retry on the next scan.
		m_bPortConfigured[nPort] = TRUE;
		
		CLogger::Get ()->Write (FromHub, LogDebug, "Port %u: Device configured", nPort+1);
	}

	// again check for over-current
	TUSBHubStatus *pHubStatus = new TUSBHubStatus;
	assert (pHubStatus != 0);

	if (pHost->ControlMessage (pEndpoint0,
		REQUEST_IN | REQUEST_CLASS,
		GET_STATUS, 0, 0, pHubStatus, sizeof *pHubStatus) != (int) sizeof *pHubStatus)
	{
		CLogger::Get ()->Write (FromHub, LogError, "Cannot get hub status");

		delete pHubStatus;

		return FALSE;
	}

	if (pHubStatus->wHubStatus & HUB_OVER_CURRENT__MASK)
	{
		for (unsigned nPort = 0; nPort < m_nPorts; nPort++)
		{
			pHost->ControlMessage (pEndpoint0,
				REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				CLEAR_FEATURE, PORT_POWER, nPort+1, 0, 0);
		}

		CLogger::Get ()->Write (FromHub, LogError, "Hub over-current condition");

		delete pHubStatus;

		return FALSE;
	}

	delete pHubStatus;
	pHubStatus = 0;

	boolean bResult = TRUE;

	for (unsigned nPort = 0; nPort < m_nPorts; nPort++)
	{
		if (pHost->ControlMessage (pEndpoint0,
			REQUEST_IN | REQUEST_CLASS | REQUEST_TO_OTHER,
			GET_STATUS, 0, nPort+1, m_pStatus[nPort], 4) != 4)
		{
			continue;
		}

		if (m_pStatus[nPort]->wPortStatus & PORT_OVER_CURRENT__MASK)
		{
			pHost->ControlMessage (pEndpoint0,
				REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				CLEAR_FEATURE, PORT_POWER, nPort+1, 0, 0);

			CLogger::Get ()->Write (FromHub, LogError,
						"Over-current condition on port %u", nPort+1);

			CountOverCurrent (nPort);

			delete m_pDevice[nPort];
			m_pDevice[nPort] = 0;
			m_bPortConfigured[nPort] = FALSE;
		}
	}

	return bResult;
}






boolean CUSBStandardHub::RetryPort (unsigned nPortIndex, unsigned *pTry)
{
	CUSBHostController *pHost = GetHost ();
	assert (pHost != 0);

	CUSBEndpoint *pEndpoint0 = GetEndpoint0 ();
	assert (pEndpoint0 != 0);

	assert (pTry != 0);
	if (   *pTry >= 4
	    || pHost->ControlMessage (pEndpoint0,
				      REQUEST_IN | REQUEST_CLASS | REQUEST_TO_OTHER,
				      GET_STATUS, 0, nPortIndex+1, m_pStatus[nPortIndex], 4) != 4
	    || !(m_pStatus[nPortIndex]->wPortStatus & PORT_CONNECTION__MASK))
	{
		return FALSE;
	}

	++*pTry;

	CLogger::Get ()->Write (FromHub, LogWarning,
				"Port %u: Try %u to initialize device", nPortIndex+1, *pTry);

	if (   *pTry == 3
	    && !m_bPortPowerCycled[nPortIndex])
	{
		m_bPortPowerCycled[nPortIndex] = TRUE;

		CLogger::Get ()->Write (FromHub, LogWarning, "Port %u: Power cycle", nPortIndex+1);

		pHost->ControlMessage (pEndpoint0,
				       REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				       CLEAR_FEATURE, PORT_POWER, nPortIndex+1, 0, 0);

		CTimer::Get ()->MsDelay (500);

		pHost->ControlMessage (pEndpoint0,
				       REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				       SET_FEATURE, PORT_POWER, nPortIndex+1, 0, 0);

		CTimer::Get ()->MsDelay (510);
	}

	CTimer::Get ()->MsDelay (200);

	return TRUE;
}

boolean CUSBStandardHub::StartStatusChangeRequest (void)
{
	assert (m_nPorts > 0);
	size_t nBufSize = (m_nPorts + 8) / 8;

	if (m_pStatusChangeBuffer == 0)
	{
		m_pStatusChangeBuffer = new u8[nBufSize];
		assert (m_pStatusChangeBuffer != 0);
	}

	memset (m_pStatusChangeBuffer, 0, nBufSize);

	assert (m_pInterruptEndpoint != 0);
	CUSBRequest *pURB = new CUSBRequest (m_pInterruptEndpoint, m_pStatusChangeBuffer, nBufSize);
	assert (pURB != 0);
	pURB->SetCompletionRoutine (CompletionStub, 0, this);

	return GetHost ()->SubmitAsyncRequest (pURB);
}

void CUSBStandardHub::CompletionRoutine (CUSBRequest *pURB)
{
	assert (pURB != 0);

	if (pURB->GetStatus () != 0)
	{
		m_nErrorCount = 0;

		if (pURB->GetResultLength () > 0)
		{
			GetHost ()->PortStatusChanged (this);
		}
		else
		{
			StartStatusChangeRequest ();
		}
	}
	else
	{



		boolean bRestart = TRUE;
		if (   pURB->GetUSBError () != USBErrorFrameOverrun
		    && pURB->GetUSBError () != USBErrorTransaction)
		{
			unsigned nNowHZ = CTimer::Get ()->GetTicks ();
			if (   m_nErrorCount > 0
			    && nNowHZ - m_nLastErrorTicksHZ >= MSEC2HZ (2000))
			{
				m_nErrorCount = 0;
			}
			m_nLastErrorTicksHZ = nNowHZ;

			bRestart = ++m_nErrorCount < 50;
		}

		if (bRestart)
		{
			StartStatusChangeRequest ();
		}
	}

	delete pURB;
}

void CUSBStandardHub::CompletionStub (CUSBRequest *pURB, void *pParam, void *pContext)
{
	CUSBStandardHub *pThis = (CUSBStandardHub *) pContext;
	assert (pThis != 0);

	pThis->CompletionRoutine (pURB);
}


void CUSBStandardHub::HandleHubStatusChange (void)
{
	TUSBHubStatus HubStatus ALIGN (4);
	if (GetHost ()->ControlMessage (GetEndpoint0 (),
		REQUEST_IN | REQUEST_CLASS,
		GET_STATUS, 0, 0, &HubStatus, sizeof HubStatus) != (int) sizeof HubStatus)
	{
		CLogger::Get ()->Write (FromHub, LogWarning, "Cannot get hub status");

		return;
	}

	if (HubStatus.wHubChange & C_HUB_LOCAL_POWER_LOST__MASK)
	{
		GetHost ()->ControlMessage (GetEndpoint0 (),
			REQUEST_OUT | REQUEST_CLASS,
			CLEAR_FEATURE, C_HUB_LOCAL_POWER, 0, 0, 0);

		CLogger::Get ()->Write (FromHub, LogWarning, "Local power %s",
					HubStatus.wHubStatus & HUB_LOCAL_POWER_LOST__MASK ? "lost" : "is good");
	}

	if (HubStatus.wHubChange & C_HUB_OVER_CURRENT__MASK)
	{
		GetHost ()->ControlMessage (GetEndpoint0 (),
			REQUEST_OUT | REQUEST_CLASS,
			CLEAR_FEATURE, C_HUB_OVER_CURRENT, 0, 0, 0);

		CLogger::Get ()->Write (FromHub, LogWarning, "Hub over-current condition %s",
					HubStatus.wHubStatus & HUB_OVER_CURRENT__MASK ? "found" : "is gone");

		if (!(HubStatus.wHubStatus & HUB_OVER_CURRENT__MASK))
		{
			CTimer::Get ()->MsDelay (500);

			for (unsigned nPort = 0; nPort < m_nPorts; nPort++)
			{
				PowerOnPort (nPort);
			}
		}
	}
}

void CUSBStandardHub::CountOverCurrent (unsigned nPortIndex)
{
	assert (nPortIndex < m_nPorts);

	unsigned nNowHZ = CTimer::Get ()->GetTicks ();
	if (nNowHZ - m_nOverCurrentHZ[nPortIndex] >= 10 * HZ)
	{
		m_nOverCurrent[nPortIndex] = 0;
	}

	m_nOverCurrentHZ[nPortIndex] = nNowHZ;
	m_nOverCurrent[nPortIndex]++;
}


void CUSBStandardHub::PowerOnPort (unsigned nPortIndex)
{
	assert (nPortIndex < m_nPorts);

	if (   m_nOverCurrent[nPortIndex] >= 3
	    && CTimer::Get ()->GetTicks () - m_nOverCurrentHZ[nPortIndex] < 10 * HZ)
	{
		return;
	}

	GetHost ()->ControlMessage (GetEndpoint0 (),
		REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
		SET_FEATURE, PORT_POWER, nPortIndex+1, 0, 0);
}

void CUSBStandardHub::HandlePortStatusChange (void)
{
	assert (m_pStatusChangeBuffer != 0);
	u16 usStatusBitmap = m_pStatusChangeBuffer[0];
	if (m_nPorts > 7)
	{
		assert (m_nPorts <= 15);
		usStatusBitmap |= (u16) m_pStatusChangeBuffer[1] << 8;
	}

	//CLogger::Get ()->Write (FromHub, LogDebug, "Status change (0x%04X)",
	//			(unsigned) usStatusBitmap);

	if (usStatusBitmap & 1)
	{
		HandleHubStatusChange ();
	}

	for (unsigned nPort = 0; nPort < m_nPorts; nPort++)
	{
		if (!(usStatusBitmap & (1 << (nPort+1))))
		{
			continue;
		}

		if (GetHost ()->ControlMessage (GetEndpoint0 (),
			REQUEST_IN | REQUEST_CLASS | REQUEST_TO_OTHER,
			GET_STATUS, 0, nPort+1, m_pStatus[nPort], 4) != 4)
		{

			CLogger::Get ()->Write (FromHub, LogWarning,
						"Cannot get port status (port %u)", nPort+1);

			continue;
		}

		u16 usChangeStatus = m_pStatus[nPort]->wChangeStatus;

		//CLogger::Get ()->Write (FromHub, LogDebug, "Change status is 0x%04X (port %u)",
		//			(unsigned) usChangeStatus, nPort+1);

		if (usChangeStatus & C_PORT_SUSPEND__MASK)
		{
			GetHost ()->ControlMessage (GetEndpoint0 (),
				REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				CLEAR_FEATURE, C_PORT_SUSPEND, nPort+1, 0, 0);
		}

		if (usChangeStatus & C_PORT_OVER_CURRENT__MASK)
		{


			GetHost ()->ControlMessage (GetEndpoint0 (),
				REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				CLEAR_FEATURE, C_PORT_OVER_CURRENT, nPort+1, 0, 0);

			CLogger::Get ()->Write (FromHub, LogWarning,
						"Over-current condition on port %u", nPort+1);

			CountOverCurrent (nPort);

			CTimer::Get ()->MsDelay (100);

			PowerOnPort (nPort);
		}

		if (usChangeStatus & C_PORT_ENABLE__MASK)
		{
			if (GetHost ()->ControlMessage (GetEndpoint0 (),
				REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				CLEAR_FEATURE, C_PORT_ENABLE, nPort+1, 0, 0) < 0)
			{
				CLogger::Get ()->Write (FromHub, LogWarning,
							"Cannot clear C_PORT_ENABLE (port %u)",
							nPort+1);
			}
		}

		if (usChangeStatus & C_PORT_RESET__MASK)
		{
			if (GetHost ()->ControlMessage (GetEndpoint0 (),
				REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				CLEAR_FEATURE, C_PORT_RESET, nPort+1, 0, 0) < 0)
			{
				CLogger::Get ()->Write (FromHub, LogWarning,
							"Cannot clear C_PORT_RESET (port %u)",
							nPort+1);
			}
		}

		if (usChangeStatus & C_PORT_CONNECTION__MASK)
		{
			if (GetHost ()->ControlMessage (GetEndpoint0 (),
				REQUEST_OUT | REQUEST_CLASS | REQUEST_TO_OTHER,
				CLEAR_FEATURE, C_PORT_CONNECTION, nPort+1, 0, 0) < 0)
			{
				CLogger::Get ()->Write (FromHub, LogWarning,
							"Cannot clear C_PORT_CONNECTION (port %u)",
							nPort+1);
			}

			if (m_pStatus[nPort]->wPortStatus & PORT_CONNECTION__MASK)
			{
				//CLogger::Get ()->Write (FromHub, LogDebug,
				//			"Device connected (port %u)", nPort+1);

				if (m_pDevice[nPort] == 0)
				{
					ReScanDevices ();
				}
			}
			else
			{
				//CLogger::Get ()->Write (FromHub, LogDebug,
				//			"Device disconnected (port %u)", nPort+1);

				m_bPortPowerCycled[nPort] = FALSE;

				if (m_pDevice[nPort] != 0)
				{
					RemoveDeviceAt (nPort);
				}
			}
		}



		if (   (usChangeStatus & (C_PORT_CONNECTION__MASK | C_PORT_ENABLE__MASK))
		    && (m_pStatus[nPort]->wPortStatus & PORT_CONNECTION__MASK)
		    && !(m_pStatus[nPort]->wPortStatus & PORT_ENABLE__MASK)
		    && m_pDevice[nPort] != 0)
		{
			RemoveDeviceAt (nPort);

			ReScanDevices ();
		}
	}

	if (!StartStatusChangeRequest ())
	{
		CLogger::Get ()->Write (FromHub, LogError, "Cannot restart request");
	}
}
