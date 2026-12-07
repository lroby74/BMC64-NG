//
// reassemblyqueue.cpp
//
// Circle - A C++ bare metal environment for Raspberry Pi
// Copyright (C) 2025  R. Stange <rsta2@gmx.net>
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
#include <circle/net/reassemblyqueue.h>
#include <circle/logger.h>
#include <assert.h>

LOGMODULE ("tcpraq");

// Modulo 32 sequence number arithmetic
static inline boolean lt (u32 x, u32 y)
{
	return static_cast<int> (x - y) < 0;
}

static inline boolean le (u32 x, u32 y)
{
	return static_cast<int> (x - y) <= 0;
}

CReassemblyQueue::CReassemblyQueue (CNetBufferQueue *pRxQueue, size_t ulMaxBytes)
:	m_pRxQueue (pRxQueue),
	m_ulMaxBytes (ulMaxBytes),
	m_ulCurrentBytes (0),
	m_bEnabled (TRUE)
{
}

CReassemblyQueue::~CReassemblyQueue (void)
{
	Flush ();

	m_ulMaxBytes = 0;
	m_pRxQueue = nullptr;
}


volatile unsigned bmc_tcp_raq_accodati = 0;
volatile unsigned bmc_tcp_raq_rimessi = 0;
volatile unsigned bmc_tcp_raq_piena = 0;
volatile unsigned bmc_tcp_raq_vecchi = 0;

boolean CReassemblyQueue::Enqueue (u32 nSEG_SEQ, CNetBuffer *pPacket)
{
	if (!m_bEnabled)
	{
		return FALSE;
	}

	assert (pPacket);
	assert (m_ulCurrentBytes <= m_ulMaxBytes);

	size_t ulLength = pPacket->GetLength ();
	if (ulLength == 0)
	{
		return FALSE;
	}

	if (m_ulCurrentBytes + ulLength > m_ulMaxBytes)
	{
		bmc_tcp_raq_piena++;

		return FALSE;
	}





	TPtrListElement *pLastElem = nullptr;
	TPtrListElement *pNextElem = nullptr;
	for (TPtrListElement *pElem = m_List.GetFirst (); pElem; pElem = m_List.GetNext (pElem))
	{
		CNetBuffer *pNetBuffer = static_cast<CNetBuffer *> (CPtrList::GetPtr (pElem));
		assert (pNetBuffer);

		const u32 *pSequenceNumber =
			static_cast<const u32 *> (pNetBuffer->GetPrivateData ());
		assert (pSequenceNumber);
		u32 nSequenceNumber = *pSequenceNumber;

		if (   nSEG_SEQ == nSequenceNumber
		    && ulLength <= pNetBuffer->GetLength ())	// segment already queued
		{
			return FALSE;
		}

		if (lt (nSEG_SEQ, nSequenceNumber))
		{
			pNextElem = pElem;

			break;
		}

		pLastElem = pElem;
	}

	pPacket->SetPrivateData (&nSEG_SEQ, sizeof nSEG_SEQ);

	if (pNextElem != nullptr)
	{
		m_List.InsertBefore (pNextElem, pPacket);
	}
	else
	{
		m_List.InsertAfter (pLastElem, pPacket);
	}

	m_ulCurrentBytes += ulLength;
	bmc_tcp_raq_accodati++;

	return TRUE;
}

u32 CReassemblyQueue::Dequeue (u32 nRCV_NXT)
{
	if (!m_bEnabled)
	{
		return nRCV_NXT;
	}

	assert (m_pRxQueue);

	TPtrListElement *pElem;
	while ((pElem = m_List.GetFirst ()) != nullptr)
	{
		CNetBuffer *pNetBuffer = static_cast<CNetBuffer *> (CPtrList::GetPtr (pElem));
		assert (pNetBuffer);

		const u32 *pSequenceNumber =
			static_cast<const u32 *> (pNetBuffer->GetPrivateData ());
		assert (pSequenceNumber);
		u32 nSequenceNumber = *pSequenceNumber;
		size_t ulLength = pNetBuffer->GetLength ();




		if (le (static_cast<u32> (nSequenceNumber + ulLength), nRCV_NXT))
		{
			m_ulCurrentBytes -= ulLength;
			m_List.Remove (pElem);
			delete pNetBuffer;
			bmc_tcp_raq_vecchi++;

			continue;
		}

		if (lt (nSequenceNumber, nRCV_NXT))
		{
			u32 nOld = nRCV_NXT - nSequenceNumber;
			pNetBuffer->RemoveHeader (nOld);
			m_ulCurrentBytes -= nOld;
			ulLength -= nOld;
			nSequenceNumber = nRCV_NXT;
			pNetBuffer->SetPrivateData (&nSequenceNumber, sizeof nSequenceNumber);
			bmc_tcp_raq_vecchi++;
		}

		if (nRCV_NXT != nSequenceNumber)
		{
			break;
		}

		nRCV_NXT += ulLength;
		m_ulCurrentBytes -= ulLength;

		m_List.Remove (pElem);

		m_pRxQueue->Enqueue (pNetBuffer);
		bmc_tcp_raq_rimessi++;
	}

	return nRCV_NXT;
}

void CReassemblyQueue::Flush (void)
{
	TPtrListElement *pElem;
	while ((pElem = m_List.GetFirst ()) != nullptr)
	{
		CNetBuffer *pNetBuffer = static_cast<CNetBuffer *> (CPtrList::GetPtr (pElem));
		assert (pNetBuffer);

		m_ulCurrentBytes -= pNetBuffer->GetLength ();

		m_List.Remove (pElem);

		delete pNetBuffer;
	}

	assert (!m_ulCurrentBytes);
}
