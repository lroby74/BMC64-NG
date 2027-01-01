//
// usbaudiofunctopology.cpp
//
// Circle - A C++ bare metal environment for Raspberry Pi
// Copyright (C) 2022-2023  R. Stange <rsta2@o2online.de>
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
#include <circle/usb/usbaudiofunctopology.h>
#include <circle/usb/usb.h>
#include <circle/logger.h>
#include <circle/string.h>
#include <circle/macros.h>
#include <circle/util.h>
#include <assert.h>

LOGMODULE ("uaudiotopo");

////////////////////////////////////////////////////////////////////////////////

CUSBAudioEntity::CUSBAudioEntity (TEntityType Type)
:	m_EntityType (Type),
	m_ID (UndefinedID),
	m_nSources (0),
	m_nChannels (0)
{
	memset (m_SourceID, UndefinedID, sizeof m_SourceID);
}

CUSBAudioEntity::TEntityType CUSBAudioEntity::GetEntityType (void) const
{
	return m_EntityType;
}

void CUSBAudioEntity::SetID (TEntityID ID)
{
	assert (ID != UndefinedID);

	m_ID = ID;
}

CUSBAudioEntity::TEntityID CUSBAudioEntity::GetID (void) const
{
	return m_ID;
}

void CUSBAudioEntity::SetNumSources (unsigned nSources)
{
	assert (nSources <= MaximumSourceIndex+1);

	m_nSources = nSources;
}

void CUSBAudioEntity::SetSourceID (unsigned Index, TEntityID ID)
{
	assert (Index <= m_nSources);
	assert (m_SourceID[Index] == UndefinedID);

	m_SourceID[Index] = ID;
}

void CUSBAudioEntity::SetSourceID (TEntityID ID)
{
	SetNumSources (1);
	SetSourceID (0, ID);
}

unsigned CUSBAudioEntity::GetNumSources (void) const
{
	return m_nSources;
}

CUSBAudioEntity::TEntityID CUSBAudioEntity::GetSourceID (unsigned Index) const
{
	assert (Index <= m_nSources);

	return m_SourceID[Index];
}

void CUSBAudioEntity::SetNumChannels (unsigned nChannels)
{
	assert (nChannels <= MaximumChannelIndex);

	m_nChannels = nChannels;
}

unsigned CUSBAudioEntity::GetNumChannels (void) const
{
	assert (m_nChannels <= MaximumChannelIndex);

	return m_nChannels;
}

void CUSBAudioEntity::Dump (void)
{
	CString Sources (", src ");
	for (unsigned i = 0; i < m_nSources; i++)
	{
		CString String;
		String.Format ("%u", (unsigned) m_SourceID[i]);

		if (i)
		{
			Sources.Append (", ");
		}

		Sources.Append (String);
	}

	if (Sources.GetLength () <= 6)
	{
		Sources = "";
	}

	LOGDBG ("Entity #%u (type %u, %u chans%s)",
		m_ID, m_EntityType, m_nChannels, (const char *) Sources);
}

////////////////////////////////////////////////////////////////////////////////

CUSBAudioTerminal::CUSBAudioTerminal (const TUSBAudioControlInterfaceDescriptor *pDesc,
				      boolean bVer200)
:	CUSBAudioEntity (EntityTerminal),
	m_ClockSourceID (UndefinedID)
{
	assert (pDesc);

	m_bIsInput = pDesc->bDescriptorSubtype == USB_AUDIO_CTL_IFACE_SUBTYPE_INPUT_TERMINAL;

	if (m_bIsInput)
	{
		if (bVer200)
		{
			SetID (pDesc->Ver200.InputTerminal.bTerminalID);

			m_usTerminalType = pDesc->Ver200.InputTerminal.wTerminalType;
			m_ClockSourceID = pDesc->Ver200.InputTerminal.bCSourceID;

			SetNumChannels (pDesc->Ver200.InputTerminal.bNrChannels);
		}
		else
		{
			SetID (pDesc->Ver100.InputTerminal.bTerminalID);

			m_usTerminalType = pDesc->Ver100.InputTerminal.wTerminalType;

			SetNumChannels (pDesc->Ver100.InputTerminal.bNrChannels);
		}

		if (   GetNumChannels () == 0
		    && m_usTerminalType == USB_AUDIO_TERMINAL_TYPE_USB_STREAMING)
		{
			SetNumChannels (2);
		}
	}
	else
	{
		assert (pDesc->bDescriptorSubtype == USB_AUDIO_CTL_IFACE_SUBTYPE_OUTPUT_TERMINAL);

		if (bVer200)
		{
			SetID (pDesc->Ver200.OutputTerminal.bTerminalID);
			SetSourceID (pDesc->Ver200.OutputTerminal.bSourceID);

			m_usTerminalType = pDesc->Ver200.OutputTerminal.wTerminalType;
			m_ClockSourceID = pDesc->Ver200.OutputTerminal.bCSourceID;
		}
		else
		{
			SetID (pDesc->Ver100.OutputTerminal.bTerminalID);
			SetSourceID (pDesc->Ver100.OutputTerminal.bSourceID);

			m_usTerminalType = pDesc->Ver100.OutputTerminal.wTerminalType;
		}
	}
}

boolean CUSBAudioTerminal::IsInput (void) const
{
	return m_bIsInput;
}

u16 CUSBAudioTerminal::GetTerminalType (void) const
{
	return m_usTerminalType;
}

CUSBAudioEntity::TEntityID CUSBAudioTerminal::GetClockSourceID (void) const
{
	return m_ClockSourceID;
}

////////////////////////////////////////////////////////////////////////////////

CUSBAudioMixerUnit::CUSBAudioMixerUnit (const TUSBAudioControlInterfaceDescriptor *pDesc,
					boolean bVer200)
:	CUSBAudioEntity (EntityMixerUnit)
{
	assert (pDesc);
	assert (pDesc->bDescriptorSubtype == USB_AUDIO_CTL_IFACE_SUBTYPE_MIXER_UNIT);

	if (bVer200)
	{
		SetID (pDesc->Ver200.MixerUnit.bUnitID);

		SetNumSources (pDesc->Ver200.MixerUnit.bNrInPins);
		for (unsigned i = 0; i < GetNumSources (); i++)
		{
			SetSourceID (i, pDesc->Ver200.MixerUnit.baSourceID[i]);
		}

		const TUSBAudioControlMixerUnitTrailerVer200 *pTrailer =
			reinterpret_cast<const TUSBAudioControlMixerUnitTrailerVer200 *> (
				&pDesc->Ver200.MixerUnit.baSourceID[GetNumSources ()]);

		SetNumChannels (pTrailer->bNrChannels);
	}
	else
	{
		SetID (pDesc->Ver100.MixerUnit.bUnitID);

		SetNumSources (pDesc->Ver100.MixerUnit.bNrInPins);
		for (unsigned i = 0; i < GetNumSources (); i++)
		{
			SetSourceID (i, pDesc->Ver100.MixerUnit.baSourceID[i]);
		}

		const TUSBAudioControlMixerUnitTrailerVer100 *pTrailer =
			reinterpret_cast<const TUSBAudioControlMixerUnitTrailerVer100 *> (
				&pDesc->Ver100.MixerUnit.baSourceID[GetNumSources ()]);

		SetNumChannels (pTrailer->bNrChannels);
	}
}

////////////////////////////////////////////////////////////////////////////////

CUSBAudioSelectorUnit::CUSBAudioSelectorUnit (const TUSBAudioControlInterfaceDescriptor *pDesc,
					      boolean bVer200)
:	CUSBAudioEntity (EntitySelectorUnit)
{
	assert (pDesc);
	assert (pDesc->bDescriptorSubtype == USB_AUDIO_CTL_IFACE_SUBTYPE_SELECTOR_UNIT);

	if (bVer200)
	{
		SetID (pDesc->Ver200.SelectorUnit.bUnitID);

		SetNumSources (pDesc->Ver200.SelectorUnit.bNrInPins);
		for (unsigned i = 0; i < GetNumSources (); i++)
		{
			SetSourceID (i, pDesc->Ver200.SelectorUnit.baSourceID[i]);
		}
	}
	else
	{
		SetID (pDesc->Ver100.SelectorUnit.bUnitID);

		SetNumSources (pDesc->Ver100.SelectorUnit.bNrInPins);
		for (unsigned i = 0; i < GetNumSources (); i++)
		{
			SetSourceID (i, pDesc->Ver100.SelectorUnit.baSourceID[i]);
		}
	}
}

////////////////////////////////////////////////////////////////////////////////

CUSBAudioFeatureUnit::CUSBAudioFeatureUnit (const TUSBAudioControlInterfaceDescriptor *pDesc,
					    boolean bVer200)
:	CUSBAudioEntity (EntityFeatureUnit)
{
	assert (pDesc);
	assert (pDesc->bDescriptorSubtype == USB_AUDIO_CTL_IFACE_SUBTYPE_FEATURE_UNIT);

	memset (m_nControls, 0, sizeof m_nControls);

	if (bVer200)
	{
		SetID (pDesc->Ver200.FeatureUnit.bUnitID);
		SetSourceID (pDesc->Ver200.FeatureUnit.bSourceID);

		SetNumChannels ((pDesc->bLength-10) / 4);

		for (unsigned i = 0; i <= GetNumChannels (); i++)
		{
			m_nControls[i] = pDesc->Ver200.FeatureUnit.bmaControls[i];
		}
	}
	else
	{
		SetID (pDesc->Ver100.FeatureUnit.bUnitID);
		SetSourceID (pDesc->Ver100.FeatureUnit.bSourceID);


		unsigned nControlSize = pDesc->Ver100.FeatureUnit.bControlSize;
		SetNumChannels ((pDesc->bLength-7-nControlSize) / nControlSize);

		for (unsigned i = 0; i <= GetNumChannels (); i++)
		{
			const u8 *pControls = &pDesc->Ver100.FeatureUnit.bmaControls[i * nControlSize];
			u16 bmaControls = pControls[0];
			if (nControlSize > 1)
			{
				bmaControls |= pControls[1] << 8;
			}

			u32 nControls = 0;
			for (unsigned j = 0; j < 16; j++)
			{
				if (bmaControls & BIT (j))
				{
					nControls |= (u32) ControlReadWrite << (j+j);
				}
			}

			m_nControls[i] = nControls;
		}
	}
}

CUSBAudioFeatureUnit::TControlStatus CUSBAudioFeatureUnit::GetControlStatus (unsigned nChannel,
									     TControl Control) const
{
	assert (Control < MaximumControl);
	if (nChannel > GetNumChannels ())
	{
		return ControlNotPresent;
	}

	return static_cast<TControlStatus> ((m_nControls[nChannel] >> (Control*2)) & 3);
}

////////////////////////////////////////////////////////////////////////////////

CUSBAudioClockSource::CUSBAudioClockSource (const TUSBAudioControlInterfaceDescriptor *pDesc,
					    boolean bVer200)
:	CUSBAudioEntity (EntityClockSource)
{
	assert (pDesc);
	assert (pDesc->bDescriptorSubtype == USB_AUDIO_CTL_IFACE_SUBTYPE_CLOCK_SOURCE);
	assert (bVer200);

	SetID (pDesc->Ver200.ClockSource.bClockID);
}

////////////////////////////////////////////////////////////////////////////////

CUSBAudioClockSelector::CUSBAudioClockSelector (const TUSBAudioControlInterfaceDescriptor *pDesc,
						boolean bVer200)
:	CUSBAudioEntity (EntityClockSelector)
{
	assert (pDesc);
	assert (pDesc->bDescriptorSubtype == USB_AUDIO_CTL_IFACE_SUBTYPE_CLOCK_SELECTOR);
	assert (bVer200);

	SetID (pDesc->Ver200.ClockSelector.bClockID);

	SetNumSources (pDesc->Ver200.ClockSelector.bNrInPins);
	for (unsigned i = 0; i < GetNumSources (); i++)
	{
		SetSourceID (i, pDesc->Ver200.ClockSelector.baCSourceID[i]);
	}
}

////////////////////////////////////////////////////////////////////////////////

CUSBAudioFunctionTopology::CUSBAudioFunctionTopology (void)
{
	memset (m_pEntity, 0, sizeof m_pEntity);
}

CUSBAudioFunctionTopology::~CUSBAudioFunctionTopology (void)
{
	for (unsigned i = 0; i <= CUSBAudioEntity::MaximumID; i++)
	{
		delete m_pEntity[i];
		m_pEntity[i] = nullptr;
	}
}


static boolean IsValidDescriptor (const TUSBAudioControlInterfaceDescriptor *pDesc, boolean bVer200)
{
	const u8 *pBytes = (const u8 *) pDesc;
	const unsigned nLength = pDesc->bLength;
	if (   nLength < 5
	    || pBytes[3] == CUSBAudioEntity::UndefinedID)
	{
		return FALSE;
	}


	const unsigned nPins = pBytes[4];
	const boolean bPinsOK =    nPins <= CUSBAudioEntity::MaximumSourceIndex+1
				&& nLength >= 5 + nPins;

	switch (pDesc->bDescriptorSubtype)
	{
	case USB_AUDIO_CTL_IFACE_SUBTYPE_INPUT_TERMINAL:
		return bVer200 ? nLength >= 17 && pDesc->Ver200.InputTerminal.bNrChannels
							<= CUSBAudioEntity::MaximumChannelIndex
			       : nLength >= 12 && pDesc->Ver100.InputTerminal.bNrChannels
							<= CUSBAudioEntity::MaximumChannelIndex;

	case USB_AUDIO_CTL_IFACE_SUBTYPE_OUTPUT_TERMINAL:
		return nLength >= (bVer200 ? 12 : 9);

	case USB_AUDIO_CTL_IFACE_SUBTYPE_MIXER_UNIT:
		return    bPinsOK
		       && nLength > 5 + nPins
		       && pBytes[5 + nPins] <= CUSBAudioEntity::MaximumChannelIndex;

	case USB_AUDIO_CTL_IFACE_SUBTYPE_SELECTOR_UNIT:
		return bPinsOK;

	case USB_AUDIO_CTL_IFACE_SUBTYPE_FEATURE_UNIT:
		if (bVer200)
		{
			return nLength >= 10;
		}
		return    nLength >= 7
		       && pBytes[5] >= 1
		       && nLength >= 7U + pBytes[5]
		       && (nLength-7-pBytes[5]) / pBytes[5] <= CUSBAudioEntity::MaximumChannelIndex;

	case USB_AUDIO_CTL_IFACE_SUBTYPE_CLOCK_SOURCE:
		return bVer200;

	case USB_AUDIO_CTL_IFACE_SUBTYPE_CLOCK_SELECTOR:
		return bVer200 && bPinsOK;

	default:
		return TRUE;
	}
}

boolean CUSBAudioFunctionTopology::Parse (
	const TUSBAudioControlInterfaceDescriptor *pDescriptorHeader, unsigned nBytes)
{
	const TUSBAudioControlInterfaceDescriptor *pDesc = pDescriptorHeader;
	assert (pDesc);








	const u8 *pEnd = (const u8 *) pDescriptorHeader + nBytes;
	unsigned nGuard = 0;
	boolean bFound = FALSE;

	while (   (const u8 *) pDesc + 3 <= pEnd
	       && pDesc->bDescriptorType == DESCRIPTOR_CS_INTERFACE)
	{
		if ((const u8 *) pDesc + pDesc->bLength > pEnd)
		{


			break;
		}

		if (   pDesc->bLength < 3
		    || ++nGuard > MaxDescriptors)
		{

			LOGWARN ("Malformed audio control descriptors");

			break;
		}

		if (   pDesc->bDescriptorSubtype != USB_AUDIO_CTL_IFACE_SUBTYPE_HEADER
		    && !IsValidDescriptor (pDesc, m_bVer200))
		{
			LOGWARN ("Invalid entity descriptor ignored (%u, %u bytes)",
				 (unsigned) pDesc->bDescriptorSubtype, (unsigned) pDesc->bLength);

			pDesc = (TUSBAudioControlInterfaceDescriptor *) ((u8 *) pDesc + pDesc->bLength);

			continue;
		}

		CUSBAudioEntity *pEntity = nullptr;

		switch (pDesc->bDescriptorSubtype)
		{
		case USB_AUDIO_CTL_IFACE_SUBTYPE_HEADER:
			if (pDesc->bLength < 8)
			{
				LOGWARN ("Malformed audio control descriptors");

				return FALSE;
			}



			m_bVer200 = pDesc->Ver200.Header.bcdADC == USB_AUDIO_CTL_IFACE_BCDADC_200;
			if (pDesc->Ver100.Header.bcdADC > USB_AUDIO_CTL_IFACE_BCDADC_200)
			{
				LOGWARN ("Unsupported audio device class version");

				return FALSE;
			}
			break;

		case USB_AUDIO_CTL_IFACE_SUBTYPE_INPUT_TERMINAL:
		case USB_AUDIO_CTL_IFACE_SUBTYPE_OUTPUT_TERMINAL:
			pEntity = new CUSBAudioTerminal (pDesc, m_bVer200);
			assert (pEntity);
			break;

		case USB_AUDIO_CTL_IFACE_SUBTYPE_MIXER_UNIT:
			pEntity = new CUSBAudioMixerUnit (pDesc, m_bVer200);
			assert (pEntity);
			break;

		case USB_AUDIO_CTL_IFACE_SUBTYPE_SELECTOR_UNIT:
			pEntity = new CUSBAudioSelectorUnit (pDesc, m_bVer200);
			assert (pEntity);
			break;

		case USB_AUDIO_CTL_IFACE_SUBTYPE_FEATURE_UNIT:
			pEntity = new CUSBAudioFeatureUnit (pDesc, m_bVer200);
			assert (pEntity);
			break;

		case USB_AUDIO_CTL_IFACE_SUBTYPE_CLOCK_SOURCE:
			pEntity = new CUSBAudioClockSource (pDesc, m_bVer200);
			assert (pEntity);
			break;

		case USB_AUDIO_CTL_IFACE_SUBTYPE_CLOCK_SELECTOR:
			pEntity = new CUSBAudioClockSelector (pDesc, m_bVer200);
			assert (pEntity);
			break;

		default:
			LOGWARN ("Unsupported entity (%u)", (unsigned) pDesc->bDescriptorSubtype);
			break;
		}

		if (pEntity)
		{
			CUSBAudioEntity::TEntityID ID = pEntity->GetID ();
			if (ID == CUSBAudioEntity::UndefinedID)
			{
				LOGWARN ("Cannot register entity");
				pEntity->Dump ();

				delete pEntity;

				return FALSE;
			}




			if (m_pEntity[ID])
			{

				LOGWARN ("Duplicate entity ID (%u) ignored", (unsigned) ID);

				delete pEntity;
			}
			else
			{
				m_pEntity[ID] = pEntity;
				bFound = TRUE;
			}
		}

		pDesc = (TUSBAudioControlInterfaceDescriptor *) ((u8 *) pDesc + pDesc->bLength);
	}

	//Dump ();

	return bFound;
}

CUSBAudioEntity *CUSBAudioFunctionTopology::GetEntity (CUSBAudioEntity::TEntityID ID) const
{
	return m_pEntity[ID];
}

CUSBAudioEntity *CUSBAudioFunctionTopology::FindEntity (CUSBAudioEntity::TEntityType EntityType,
							CUSBAudioEntity *pStartFromEntity,
							boolean bUpstream) const
{
	assert (pStartFromEntity);

	for (unsigned i = 0; i <= CUSBAudioEntity::MaximumID; i++)
	{
		if (   !m_pEntity[i]
		    || m_pEntity[i]->GetEntityType () != EntityType)
		{
			continue;
		}

		if (bUpstream)
		{
			if (FindUpstream (pStartFromEntity, m_pEntity[i]))
			{
				return m_pEntity[i];
			}
		}
		else
		{
			if (FindUpstream (m_pEntity[i], pStartFromEntity))
			{
				return m_pEntity[i];
			}
		}
	}

	return nullptr;
}

CUSBAudioEntity *CUSBAudioFunctionTopology::FindEntity (CUSBAudioEntity::TEntityType EntityType,
							unsigned nIndex) const
{
	for (unsigned i = 0; i <= CUSBAudioEntity::MaximumID; i++)
	{
		if (   !m_pEntity[i]
		    || m_pEntity[i]->GetEntityType () != EntityType)
		{
			continue;
		}

		if (nIndex-- == 0)
		{
			return m_pEntity[i];
		}
	}

	return nullptr;
}

boolean CUSBAudioFunctionTopology::FindUpstream (CUSBAudioEntity *pCurrentEntity,
						 CUSBAudioEntity *pEntityToFind) const
{
	assert (pCurrentEntity);
	assert (pEntityToFind);


	boolean bSeen[CUSBAudioEntity::MaximumID+1] = {FALSE};
	CUSBAudioEntity::TEntityID Pending[CUSBAudioEntity::MaximumID+1];
	unsigned nPending = 0;
	unsigned nNext = 0;

	while (TRUE)
	{
		for (unsigned i = 0; i < pCurrentEntity->GetNumSources (); i++)
		{
			CUSBAudioEntity::TEntityID SourceID = pCurrentEntity->GetSourceID (i);
			CUSBAudioEntity *pSource = m_pEntity[SourceID];
			if (!pSource)
			{
				LOGWARN ("Source entity not found (%u)", (unsigned) SourceID);

				continue;
			}

			if (pSource == pEntityToFind)
			{
				return TRUE;
			}

			if (!bSeen[SourceID])
			{
				bSeen[SourceID] = TRUE;
				Pending[nPending++] = SourceID;
			}
		}

		if (nNext >= nPending)
		{
			return FALSE;
		}

		pCurrentEntity = m_pEntity[Pending[nNext++]];
	}
}

void CUSBAudioFunctionTopology::Dump (void)
{
	LOGDBG ("Topology dump:");

	for (unsigned i = 0; i <= CUSBAudioEntity::MaximumID; i++)
	{
		if (m_pEntity[i])
		{
			m_pEntity[i]->Dump ();
		}
	}
}
