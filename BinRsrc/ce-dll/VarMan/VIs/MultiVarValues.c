/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */
// VarMan	VIs Interface
// -----------------------------------

#include <extcode.h>

#include <VarMan.h>
#include <VarMan_CIN.h>
#include <VMEngine.h>
#include <VMEngine_Routines.h>

#include <celib\ceMemLib.h>
#include <celib\FlattenData.h>

// >>> #CE_4.0.4-r2 2026-12-22 : all code in this file revamped

// =========================================
typedef struct {
	_VarRecord	*vp;
	int32		idx;
	int32		errc;
	Bool32		lock;
} _t_vp_rec;
// ----
static int32 __cdecl	__compare_vp_rec(const _t_vp_rec *v1, const _t_vp_rec *v2) {
	if (v1->vp < v2->vp)	return -1;
	if (v1->vp > v2->vp)	return 1;
	return 0;
}
// ===========================================
static	MgErr __cdecl __rw_multi_vars_init(
								int32		vch,
								_hLVA1Str	varNames,
								int32		numNames,
								Bool32		WriteOp,
								Bool32		atomic,
								_t_vp_rec	**ppVPRecArr,
								int32		**ppIndexArr
								)
{
	int32		i;
//	int32		numNames = (*varNames)->size;
	_VarRecord	*vp;
	_t_vp_rec	*vpr_arr;
	int32		*idx_arr;
	LVBoolean	glob;
	uInt16		errc, errc_vc;
	MgErr		err = noErr;

	if (numNames <= 0) {
		*ppVPRecArr = NULL;
		*ppIndexArr	= NULL;
		return noErr;
	}
	// ### allocate output arrays
	*ppVPRecArr	= vpr_arr = (_t_vp_rec*)DSNewPClr(numNames * sizeof(vpr_arr[0]));
	*ppIndexArr	= idx_arr = (int32*)DSNewPtr(numNames * sizeof(idx_arr[0]));
	if (!vpr_arr || !idx_arr) {
		err = mFullErr;
		goto out;
	}
	// ### check 'VC is owned' condition
	errc_vc = 0;
	__VC_ErrorIfOwned(vch, &errc_vc, NULL);

	// ### get variable pointers
	for (i=0; i < numNames; i++) {
		idx_arr[i]	= i;
		glob = (vch == -1 ? LVTRUE : LVFALSE);
		vp	 = NULL;
		errc = errc_vc;
		if (errc == 0)
			vp = __GetVarPointer(vch, &glob, (*varNames)->val[i], NULL, &errc);
		vpr_arr[i].idx	= i;
		vpr_arr[i].vp	= vp;
		vpr_arr[i].errc	= errc;
		vpr_arr[i].lock	= atomic && (vp != NULL) && (errc == 0);
	}

	// ### multi-lock variables if atomic operation requested
	if (atomic && (errc_vc == 0)) {
		if (numNames > 1) {
			// ### sort pointers
			QSort(vpr_arr, numNames, sizeof(_t_vp_rec), __compare_vp_rec);

			// ### refresh index array
			for (i=0; i < numNames; i++) {
				idx_arr[vpr_arr[i].idx] = i;
			}
			// ### deduplicate variable pointers
			for (i = 1; i < numNames; i++) {
				if (vpr_arr[i].vp == vpr_arr[i-1].vp)
					vpr_arr[i].lock	= FALSE;
			}
		}
		// ### lock variables
		for (i = 0; i < numNames; i++) {
			if (vpr_arr[i].lock)
				VARMAN_LOCK_VARIABLE(vpr_arr[i].vp, WriteOp);
		}
	}
out:
	if (err) {
		if (vpr_arr) {
			DSDisposePtr(vpr_arr);
			*ppVPRecArr = vpr_arr = NULL;
		}
		if (idx_arr) {	
			DSDisposePtr(idx_arr);
			*ppIndexArr = idx_arr = NULL;
		}
	}
	return 	err;
}
// ===========================================
static	MgErr __cdecl __rw_multi_vars_finish(
								int32		numNames,
								Bool32		WriteOp,
								Bool32		atomic,
								_t_vp_rec	**ppVPRecArr,
								int32		**ppIndexArr	)
{
	int32		i;
	_t_vp_rec	*vpr_arr = *ppVPRecArr;
	int32		*idx_arr = *ppIndexArr;
	MgErr		err = noErr;

	if (vpr_arr) {
		// ### unlock variables if atomic operation requested
		if (atomic) {
			for (i = numNames - 1; i >= 0; i--) {
				if (vpr_arr[i].lock)
					VARMAN_UNLOCK_VARIABLE(vpr_arr[i].vp, WriteOp);
			}
		}
		DSDisposePtr(vpr_arr);
		*ppVPRecArr = vpr_arr = NULL;
	}
	if (idx_arr) {	
		DSDisposePtr(idx_arr);
		*ppIndexArr = idx_arr = NULL;
	}
	return 	err;
}


// @@@@@@@@@@@@@@@@@@@@@@@@@@@@  DBL SCALARS  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//	READ multiple variables of the DBL Scalar datatype
// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
MgErr __cdecl viReadMultiVars_DBL(	int32				vch,
									_hLVA1Str			varNames,
									Bool32				atomic,
									uInt16				*errCodes,
									_VM_VI_WriteStats	*wrStats,
									float64				*dblVals)
{
	int32		i, idx;
	int32		arrSize = (*varNames)->size;
	_VarRecord	*vp;
	_t_vp_rec	*pVPRecArr = NULL;		// Var_Pointer_Record array
	int32		*pIndexArr = NULL;		// Index array: var pointer for varNames[i] = pVPRecArr[pIndexArr[i]].vp
	MgErr		err = noErr;

	// ### initialize and lock (if atomic)
	err = __rw_multi_vars_init(vch, varNames, arrSize, FALSE, atomic, &pVPRecArr, &pIndexArr);
	if (err) {
		for (i=0; i < arrSize; i++)
			vm_LVError(err, NULL, &(errCodes[i]));
		goto out;
	}
	// ### read values and stats
	for (i=0; i < arrSize; i++) {
		idx = pIndexArr[i];		// get index in the Var_Pointer_Record array
		if (pVPRecArr[idx].errc != 0) {
			errCodes[i] = (uInt16)pVPRecArr[idx].errc;
			continue;
		}
		vp = pVPRecArr[idx].vp;		// vp is valid if errc == 0

		// ### check 'VC is owned' condition
		if (__VC_ErrorIfOwned(vch, &errCodes[i], NULL))
			continue;

		// ### read data
		if (!atomic)	VARMAN_LOCK_VARIABLE(vp, FALSE);		// lock the variable (shared)
		if (vp->inf.type == VM_TYPE_DBL) {
			dblVals[i] = vp->inf.num;
			__ReadVarWritingStats(vp, &(wrStats[i]));		// 
		}
		else {
			errCodes[i] = VM_ERR_VAR_INVTYPE;
		}
		if (!atomic)	VARMAN_UNLOCK_VARIABLE(vp, FALSE);		// unlock the variable (shared)
	}
out:
 	__rw_multi_vars_finish(arrSize, FALSE, atomic, &pVPRecArr, &pIndexArr);
	return	err;
}

// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//	WRITE multiple variables of the DBL Scalar datatype
// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
MgErr __cdecl viWriteMultiVars_DBL(	int32				vch,
									_hLVA1Str			varNames,
									Bool32				atomic,
									uInt16				*errCodes,
									uInt32				*writerIDs,
									_VM_VI_WriteStats	*wrStats,
									float64				*dblVals)
{
	int32		i, idx;
	int32		arrSize = (*varNames)->size;
	_VarRecord	*vp;
	uInt32		ms;
	float64		ts;
	_t_vp_rec	*pVPRecArr = NULL;		// Var_Pointer_Record array
	int32		*pIndexArr = NULL;		// Index array: var pointer for varNames[i] = pVPRecArr[pIndexArr[i]].vp
	MgErr		err = noErr, errerr = noErr;

	// ### initialize and lock (if atomic)
	err = __rw_multi_vars_init(vch, varNames, arrSize, TRUE, atomic, &pVPRecArr, &pIndexArr);
	if (err) {
		for (i = 0; i < arrSize; i++)
			vm_LVError(err, NULL, &(errCodes[i]));
		goto out;
	}
	// ### get common time
	__GetTime_MS_TS(&ms, &ts);

	// ### write values
	for (i=0; i < arrSize; i++) {
		idx = pIndexArr[i];		// get index in the Var_Pointer_Record array
		if (pVPRecArr[idx].errc != 0) {
			errCodes[i] = (uInt16)pVPRecArr[idx].errc;
			continue;
		}
		vp = pVPRecArr[idx].vp;		// vp is valid if errc == 0

		// ### check 'VC is owned' condition
		if (__VC_ErrorIfOwned(vch, &errCodes[i], NULL))
			continue;

		// ### write data
		if (!atomic)	VARMAN_LOCK_VARIABLE(vp, TRUE);		// lock the variable (exclusive)
		if (vp->inf.type == VM_TYPE_DBL) {
			// ### write value to the variable
			vp->inf.num	 = dblVals[i];
			// ### complete writing to the variable
			vp->writerID = writerIDs[i];
			if (atomic)	__UpdateVarWritingTime(vp, ms, ts);
			else		__UpdateVarWritingTimeNow(vp);
			if (vp->hist) {
				err = _VHistory_AddCurValue(vp);	// ### add new value to the history
				if (vm_LVError(err, NULL, &(errCodes[i])))
					if (!errerr) errerr = err;
			}
			__ReadVarWritingStats(vp, &(wrStats[i]));
		}
		else {
			errCodes[i] = VM_ERR_VAR_INVTYPE;
		}
		if (!atomic)	VARMAN_UNLOCK_VARIABLE(vp, TRUE);	// unlock the variable (exclusive)
		//if (err)	break;
	}
	err = errerr;
out:
	__rw_multi_vars_finish(arrSize, TRUE, atomic, &pVPRecArr, &pIndexArr);
	return 	err;
}

// @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@  STRINGS  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//	READ multiple variables of the STRING datatype
// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
MgErr __cdecl viReadMultiVars_STR(	int32				vch,
									_hLVA1Str			varNames,
									Bool32				atomic,
									uInt16				*errCodes,
									_VM_VI_WriteStats	*wrStats,
									_hLVA1Str			strVals)
{
	int32		i, idx;
	int32		arrSize = (*varNames)->size;
	_VarRecord	*vp;
	_t_vp_rec	*pVPRecArr = NULL;		// Var_Pointer_Record array
	int32		*pIndexArr = NULL;		// Index array: var pointer for varNames[i] = pVPRecArr[pIndexArr[i]].vp
	MgErr		err = noErr, errerr = noErr;

	// ### initialize and lock (if atomic)
	err = __rw_multi_vars_init(vch, varNames, arrSize, FALSE, atomic, &pVPRecArr, &pIndexArr);
	if (err) {
		for (i = 0; i < arrSize; i++)
			vm_LVError(err, NULL, &(errCodes[i]));
		goto out;
	}
	// ### read values and stats
	for (i = 0; i < arrSize; i++) {
		idx = pIndexArr[i];		// get index in the Var_Pointer_Record array
		if (pVPRecArr[idx].errc != 0) {
			errCodes[i] = (uInt16)pVPRecArr[idx].errc;
			continue;
		}
		vp = pVPRecArr[idx].vp;		// vp is valid if errc == 0

		// ### check 'VC is owned' condition
		if (__VC_ErrorIfOwned(vch, &errCodes[i], NULL))
			continue;

		// ### read data
		if (!atomic)	VARMAN_LOCK_VARIABLE(vp, FALSE);		// lock the variable (shared)
		if (vp->inf.type == VM_TYPE_STR) {
			err = LStr_Copy((*strVals)->val[i], vp->inf.str);
			if (vm_LVError(err, NULL, &(errCodes[i])))
				if (!errerr) errerr = err;
			__ReadVarWritingStats(vp, &(wrStats[i]));	// >>> #CE_3.1.0-r6 2026-09-18
		}
		else {
			errCodes[i] = VM_ERR_VAR_INVTYPE;
		}
		if (!atomic)	VARMAN_UNLOCK_VARIABLE(vp, FALSE);		// unlock the variable (shared)
	}
	err = errerr;
out:
	__rw_multi_vars_finish(arrSize, FALSE, atomic, &pVPRecArr, &pIndexArr);
	return	err;
}

// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//	WRITE multiple variables of the STRING datatype
// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
MgErr __cdecl viWriteMultiVars_STR(	int32				vch,
									_hLVA1Str			varNames,
									Bool32				atomic,
									uInt16				*errCodes,
									uInt32				*writerIDs,
									_VM_VI_WriteStats	*wrStats,
									_hLVA1Str			strVals)
{
	int32		i, idx;
	int32		arrSize = (*varNames)->size;
	_VarRecord	*vp;
	uInt32		ms;
	float64		ts;
	_t_vp_rec	*pVPRecArr = NULL;		// Var_Pointer_Record array
	int32		*pIndexArr = NULL;		// Index array: var pointer for varNames[i] = pVPRecArr[pIndexArr[i]].vp
	MgErr		err = noErr, errerr = noErr;

	// ### initialize and lock (if atomic)
	err = __rw_multi_vars_init(vch, varNames, arrSize, TRUE, atomic, &pVPRecArr, &pIndexArr);
	if (err) {
		for (i = 0; i < arrSize; i++)
			vm_LVError(err, NULL, &(errCodes[i]));
		goto out;
	}
	// ### get common time
	__GetTime_MS_TS(&ms, &ts);

	// ### write values
	for (i=0; i < arrSize; i++) {
		idx = pIndexArr[i];		// get index in the Var_Pointer_Record array
		if (pVPRecArr[idx].errc != 0) {
			errCodes[i] = (uInt16)pVPRecArr[idx].errc;
			continue;
		}
		vp = pVPRecArr[idx].vp;		// vp is valid if errc == 0

		// ### check 'VC is owned' condition
		if (__VC_ErrorIfOwned(vch, &errCodes[i], NULL))
			continue;

		// ### write data
		if (!atomic)	VARMAN_LOCK_VARIABLE(vp, TRUE);		// lock the variable (exclusive)
		if (vp->inf.type == VM_TYPE_STR) {
			// ### write value to the variable
			err = LStr_Copy(vp->inf.str, (*strVals)->val[i]);
			if (vm_LVError(err, NULL, &(errCodes[i]))) {
				if (!errerr) errerr = err;
			}
			else {
				// ### complete writing to the variable
				vp->writerID = writerIDs[i];
				if (atomic)	__UpdateVarWritingTime(vp, ms, ts);
				else		__UpdateVarWritingTimeNow(vp);
				if (vp->hist) {
					err = _VHistory_AddCurValue(vp);	// ### add new value to the history
					if (vm_LVError(err, NULL, &(errCodes[i]))) {
						if (!errerr) errerr = err;
					}
				}
			}
			__ReadVarWritingStats(vp, &(wrStats[i]));	// >>> #CE_3.1.0-r6 2026-09-18
		}
		else {
			errCodes[i] = VM_ERR_VAR_INVTYPE;
		}
		if (!atomic)	VARMAN_UNLOCK_VARIABLE(vp, TRUE);	// unlock the variable (exclusive)
	}
	err = errerr;
out:
	__rw_multi_vars_finish(arrSize, TRUE, atomic, &pVPRecArr, &pIndexArr);
	return 	err;
}

// @@@@@@@@@@@@@@@@@@@@@@@  ARBITRARY DATA TYPES  @@@@@@@@@@@@@@@@@@@@@@@@@@@


// -------------------------------------------------------
// Typedef describes an array of values passed from/to VIs
// -------------------------------------------------------
typedef struct {
	int32		dimSize;
#if defined(_M_X64)
	int32		pad_1;
#endif
	_VarInfo	data[1];
} _VarValueArray, ** _VarValueArrayHandle;


// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//	READ multiple variables of arbitrary datatype
// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
MgErr __cdecl viReadMultiVars_ANY(	int32					vch,
									_hLVA1Str				varNames,
									Bool32					atomic,
									uInt16					*errCodes,
									_VM_VI_WriteStats		*wrStats,
									_VarValueArrayHandle	viah )
{
	int32		i, idx;
	int32		arrSize = (*varNames)->size;
	_VarRecord	*vp;
	_VarInfo	*vip;
	_t_vp_rec	*pVPRecArr = NULL;		// Var_Pointer_Record array
	int32		*pIndexArr = NULL;		// Index array: var pointer for varNames[i] = pVPRecArr[pIndexArr[i]].vp
	MgErr		err = noErr, errerr = noErr;
	LVBoolean	errf;

	// ### initialize and lock (if atomic)
	err = __rw_multi_vars_init(vch, varNames, arrSize, FALSE, atomic, &pVPRecArr, &pIndexArr);
	if (err) {
		for (i = 0; i < arrSize; i++)
			vm_LVError(err, NULL, &(errCodes[i]));
		goto out;
	}
	// ### read values and stats
	for (i = 0; i < arrSize; i++) {
		idx = pIndexArr[i];		// get index in the Var_Pointer_Record array
		if (pVPRecArr[idx].errc != 0) {
			errCodes[i] = (uInt16)pVPRecArr[idx].errc;
			continue;
		}
		vp = pVPRecArr[idx].vp;		// vp is valid if errc == 0
		vip = &((*viah)->data[i]);

		// ### check 'VC is owned' condition
		if (__VC_ErrorIfOwned(vch, &errCodes[i], NULL))
			continue;

		// ### read data
		if (!atomic)	VARMAN_LOCK_VARIABLE(vp, FALSE);		// lock the variable (shared)
		switch (vip->type = vp->inf.type) {
			case VM_TYPE_DBL:
			case VM_TYPE_IDXRANGE:
				vip->num = vp->inf.num;
				break;
			default:
			case VM_TYPE_STR:
				err = LStr_Copy(vip->str, vp->inf.str);
				if (vm_LVError(err, NULL, &(errCodes[i])))
					if (!errerr) errerr = err;
				break;
			case VM_TYPE_A1DBL:
			case VM_TYPE_A2DBL:
			case VM_TYPE_CDB:
			case VM_TYPE_A1CDB:
			case VM_TYPE_A2CDB:
			case VM_TYPE_A1STR:
			case VM_TYPE_A2STR:
				err = LStr_Copy(vip->str, vp->inf.str);
				if (vm_LVError(err, NULL, &(errCodes[i]))) {
					if (!errerr) errerr = err;
				}
				else {
					errf = LVFALSE;
					_flat_data(vip->type, vip->str, &errf);		//flats only predefined types
					if (errf)
						errCodes[i] = VM_ERR_BADDATA;
				}
				break;
		}
		__ReadVarWritingStats(vp, &(wrStats[i]));	// >>> #CE_3.1.0-r6 2026-09-18
		if (!atomic)	VARMAN_UNLOCK_VARIABLE(vp, FALSE);		// unlock the variable (shared)
	}
	err = errerr;
out:
	__rw_multi_vars_finish(arrSize, FALSE, atomic, &pVPRecArr, &pIndexArr);
	return	err;
}

// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//	WRITE multiple variables of arbitrary datatype
// $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
MgErr __cdecl viWriteMultiVars_ANY(	int32					vch, 
									_hLVA1Str				varNames,
									Bool32					atomic,
									uInt16					*errCodes,
									uInt32					*writerIDs,
									_VM_VI_WriteStats		*wrStats,
									_VarValueArrayHandle	viah )
{
	int32		i, idx;
	int32		arrSize = (*varNames)->size;
	_VarRecord	*vp;
	_VarInfo	*vip;
	uInt32		ms;
	float64		ts;
	_t_vp_rec	*pVPRecArr = NULL;		// Var_Pointer_Record array
	int32		*pIndexArr = NULL;		// Index array: var pointer for varNames[i] = pVPRecArr[pIndexArr[i]].vp
	MgErr		err = noErr, errerr = noErr;
	LVBoolean	errf;

	// ### initialize and lock (if atomic)
	err = __rw_multi_vars_init(vch, varNames, arrSize, TRUE, atomic, &pVPRecArr, &pIndexArr);
	if (err) {
		for (i = 0; i < arrSize; i++)
			vm_LVError(err, NULL, &(errCodes[i]));
		goto out;
	}
	// ### get common time
	__GetTime_MS_TS(&ms, &ts);

	// ### write values
	for (i=0; i < arrSize; i++) {
		idx = pIndexArr[i];		// get index in the Var_Pointer_Record array
		if (pVPRecArr[idx].errc != 0) {
			errCodes[i] = (uInt16)pVPRecArr[idx].errc;
			continue;
		}
		vp = pVPRecArr[idx].vp;		// vp is valid if errc == 0
		vip = &((*viah)->data[i]);

		// ### check 'VC is owned' condition
		if (__VC_ErrorIfOwned(vch, &errCodes[i], NULL))
			continue;

		// ### write data
		if (!atomic)	VARMAN_LOCK_VARIABLE(vp, TRUE);		// lock the variable (exclusive)
		if (vip->type != vp->inf.type) {
			errCodes[i] = VM_ERR_VAR_INVTYPE;
		}
		else {
			// ### write value to the variable
			switch (vip->type) {
				case VM_TYPE_DBL:
				case VM_TYPE_IDXRANGE:
					vp->inf.num = vip->num;
					break;
				default:
				case VM_TYPE_STR:
					err = LStr_Copy(vp->inf.str, vip->str);
					if (vm_LVError(err, NULL, &(errCodes[i])))
						if (!errerr) errerr = err;
					break;
				case VM_TYPE_A1DBL:
				case VM_TYPE_A2DBL:
				case VM_TYPE_CDB:
				case VM_TYPE_A1CDB:
				case VM_TYPE_A2CDB:
				case VM_TYPE_A1STR:
				case VM_TYPE_A2STR:
					errf = LVFALSE;
					_unflat_data(vip->type, vip->str, &errf);		// unflat right in the source
					if (errf)
						errCodes[i] = VM_ERR_BADDATA;
					else {
						err = LStr_Copy(vp->inf.str, vip->str);
						if (vm_LVError(err, NULL, &(errCodes[i])))
							if (!errerr) errerr = err;
					}
					break;
			}
			if (errCodes[i] == 0) {
				// ### complete writing to the variable
				vp->writerID = writerIDs[i];
				if (atomic)	__UpdateVarWritingTime(vp, ms, ts);
				else		__UpdateVarWritingTimeNow(vp);
				if (vp->hist) {
					err = _VHistory_AddCurValue(vp);	// ### add new value to the history
					if (vm_LVError(err, NULL, &(errCodes[i]))) {
						if (!errerr) errerr = err;
					}
				}
			}
		}
		__ReadVarWritingStats(vp, &(wrStats[i]));	// >>> #CE_3.1.0-r6 2026-09-18
		if (!atomic)	VARMAN_UNLOCK_VARIABLE(vp, TRUE);	// unlock the variable (exclusive)
	}
	err = errerr;
out:
	__rw_multi_vars_finish(arrSize, TRUE, atomic, &pVPRecArr, &pIndexArr);
	return 	err;
}
