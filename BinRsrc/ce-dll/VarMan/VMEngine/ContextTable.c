/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */


#include <VMEngine_VC.h>


// --------------------------------------------
// Calculates the unique VC Handle from the VC index
// updates the global 'curHandle' template
// --------------------------------------------
int32 ctbl_new_handle(int32 index)
{
	vm_curHandle = (vm_curHandle + CTBL_HANDLE_INC) & CTBL_HANDLE_MASK;
	if (!vm_curHandle)
		vm_curHandle = CTBL_HANDLE_INC;	// *** NEW : It prevents zero handle that can occur if index == 0
	return (vm_curHandle | (index & CTBL_INDEX_MASK) );
}

// --------------------------------------------
// Fills the given Variable Context (element of the Context Table)
// --------------------------------------------
MgErr ctbl_fill_el(int32 idx, int32 vch, LStrHandle Creator, int32 lifetime)
{
	_CTableEl	*cxp;
	 MgErr		err = noErr;

	cxp = &((*vm_ctblHdl)->data[idx]);

	// ***	init
	cxp->key		= vch;
	cxp->LifeTime	= lifetime;
	cxp->ownerID	= 0;		// >>> #CE_4.0.4-r2 2026-12-18

	// *** allocate LStr for name of creator
	cxp->Creator = NULL;
	if (Creator)	err = LStr_CopyOrCreate(&(cxp->Creator), Creator);
	else			err = LStr_Create(&(cxp->Creator), 0);
	if (err)	goto out;

	// *** allocate LStr for the context name
	cxp->vcName = NULL;
	if (idx == CTBL_GBLIDX)	err = LStr_CreateFromMem(&(cxp->vcName), "Global Context", -1);
	else					err = LStr_Create(&(cxp->vcName), 0);
	if (err)	goto out;

	// *** Clear miscellaneous fields
	for (idx=0; idx < CNTX_MISC_FIELDS; idx++)
		cxp->misc[idx] = 0;

	// *** Create HashTable for variables
//	if ( !(cxp->hktbl = HashTable_create()) )
//		err = mFullErr;
// >>> #CE_3.1.0 2026-08-18
	memset(&(cxp->hktbl), 0, sizeof(cxp->hktbl));
// <<< #CE_3.1.0 2026-08-18

out:
	if (err)
		ctbl_free_el(idx, TRUE);
	return err;
}

// ----------------------------
// Releases the given Variable Context (element of the Context Table)
// ----------------------------
MgErr __fastcall ctbl_free_el(int32 idx, Bool32 destroyVars)
{
	_CTableEl	*cxp;

	cxp = &((*vm_ctblHdl)->data[idx]);

	if (cxp->Creator) {	LStr_Destroy(cxp->Creator); 	cxp->Creator	= NULL; }
	if (cxp->vcName)  {	LStr_Destroy(cxp->vcName);		cxp->vcName		= NULL; }
// >>> #CE_3.1.0 2026-08-18 : disabled
////	if (cxp->hktbl)	  {	HashTable_destroy(cxp->hktbl);	cxp->hktbl		= NULL; }
//	HashTable_destroy(&(cxp->hktbl[0]));
// <<< #CE_3.1.0 2026-08-18

	Var_Delete_All(&(cxp->hktbl[0]), destroyVars);	// >>> #CE_4.0.4 2026-12-15

	cxp->key = -1;

	return noErr;
}

// ###########################################################

// ------------------------------------------------
// Creates or extends the global Context Table
// ------------------------------------------------
int32 ctbl_create(void)
{
	int32	i, newSize, first;

	if (!vm_ctblHdl) {
		// ### Create the Context Table
		// ----------------------------
//DbgPrintf(__FUNCTION__ "(): create table\n");
		if (ce_CreateOrResizeAlignedArray((UHandle*)&vm_ctblHdl, CTBL_BLKSIZE, sizeof(_CTableEl), sizeof(void*), offsetof(_CTable,data)) ) {
			first = -1;
			goto out;
		}
		first = i = 0;
	}
	else {
		// ### Extend the Context Table
		// ----------------------------
		i = (*vm_ctblHdl)->dimSize;
		newSize = i + CTBL_BLKSIZE;
//DbgPrintf(__FUNCTION__ "(): extend table from %d to %d\n", i, newSize);

		// ***** test ctbl overflow *****
		if (newSize > (CTBL_MAX_INDEX+1)) {
			first = -1;
			goto out;
		}
		// ***** extend ctbl *****
		if (ce_CreateOrResizeAlignedArray((UHandle*)&vm_ctblHdl, newSize, sizeof(_CTableEl), sizeof(void*), offsetof(_CTable,data)) ) {
			first = -2;
			goto out;
		}
		first = i;
	}
	vm_ctblPnt = *vm_ctblHdl;	// >>> #CE_3.0.2 2026-06-18

	// ### Mark new elements as free
	// -----------------------------
	for ( ; i < vm_ctblPnt->dimSize; i++) {
		vm_ctblPnt->data[i].key		= -1;
		memset(&(vm_ctblPnt->data[i].hktbl), 0, sizeof(vm_ctblPnt->data[i].hktbl));
		vm_ctblPnt->data[i].Creator	= NULL;
		vm_ctblPnt->data[i].vcName	= NULL;
	}
out:
	return first;
}

// ------------------------------------------------
// Destroys the global Context Table
// ------------------------------------------------
MgErr ContextTable_Destroy(void)
{
	int32	i;
	MgErr	err = noErr;

	if (!vm_ctblHdl)
		goto out;

//DbgPrintf(__FUNCTION__"(): ctblSize = %u\n", (*ctbl)->dimSize);

	// ### Destroy contexts (elements of the table)
	for (i=0; i < (*vm_ctblHdl)->dimSize; i++) {
		ctbl_free_el(i, FALSE);
	}
	// ### Destroy Context Table
	err = DSDisposeHandle(vm_ctblHdl);
out:
	vm_ctblHdl = NULL;
	vm_ctblPnt = NULL;
	return err;
}

// -------------------------------------------
// Creates and Initializes the global Context Table
// -------------------------------------------
MgErr ContextTable_Init(void)
{
	MgErr	err = noErr;

	// ### destroy the table if it exists
	// -----------------------------------
	ContextTable_Destroy();

	// ### create new Context Table
	// ----------------------------
	if (ctbl_create() >= 0 ) {
		// *** create the Global Variable Context (element in the Context Table)
		err = ctbl_fill_el(CTBL_GBLIDX, 0, NULL, 2);
	}
	else {
		err = mFullErr;
	}
	return err;
}

// =============================================
// Returns the index of the free element in the global Context Table
// =============================================
int32 __fastcall ctbl_find_free(void)
{
	int32	i, size;

	size = (*vm_ctblHdl)->dimSize;
	for (i=0; i < size; i++) {
		if (ctbl_is_el_free(i))
			return i;
	}
	return -1;
}


// =========================================================
// =========   Routines to operate on VC Names   ===========
// =========================================================

// -----------------------------------------
// returns TRUE if ERROR
Bool32	vcName_test_syntax(LStrHandle name)
{
	return	test_freestyle_name_syntax(LStrBuf(*name),LStrLen(*name));
}

// -----------------------------------------
int32	vcName_find_name(LStrHandle name)
{
	int32	idx, size;

	size = (*vm_ctblHdl)->dimSize;
	for (idx=0; idx < size; idx++) {
		if ( !ctbl_is_el_free(idx))
			if (LStr_Cmp(name, (*vm_ctblHdl)->data[idx].vcName))
				return idx;
	}
	return -1;
}

// -----------------------------------------
void	vcName_reset_names(void)
{
	int32	idx, size;

	size = (*vm_ctblHdl)->dimSize;
	for (idx=0; idx < size; idx++) {
		if ( !ctbl_is_el_free(idx))
			LStr_Clear((*vm_ctblHdl)->data[idx].vcName);
	}
}

