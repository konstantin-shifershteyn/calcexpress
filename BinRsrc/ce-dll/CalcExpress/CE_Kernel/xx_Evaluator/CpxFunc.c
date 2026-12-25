/* *********************************************************************
 * CalcExpress Engine (CalcExpress Toolkit for LabVIEW(TM))
 * Copyright (C) 2000-2026 Konstantin Shifershteyn. All rights reserved.
 * Distributed under the terms of the MIT License.
 * (See accompanying LICENSE file in the root directory for full terms)
 * ********************************************************************* */


// ========================================================================================
// Executes operations on datatypes other than DBL Scalar
// ========================================================================================
MgErr CpxOperation(	_CE_Instance	*ip,
					_Operation		*op,
					_OperandBase	*Lopd,
					_OperandBase	*Ropd,
					LVBoolean		*err_f)
{
	MgErr	err;

//	if (*err_f)	return noErr;

	// ### if operations are not allowed for not DBL Scalars
	if (!(ip->procPars.en_cpx)) {
		err = CE_Error(ip, "Operand(s) must be a Numeric scalar", NULL,NULL);
		*err_f = LVTRUE;
		return err;
	}

	if (op->n_ops == 1)
		err = op_opd1( ip, op1_names[op->code].exec_dbl, op1_names[op->code].exec_cdb, Lopd, err_f);
	else
		err = op_opd2( ip, op2_names[op->code].exec_dbl, op2_names[op->code].exec_cdb, Lopd, Ropd, err_f);

	return err;
}

// ========================================================================================
// Executes unary operations and functions of one argument
// ========================================================================================
MgErr	op_opd1(_CE_Instance	*ip,
				_op_dbl			exec_dbl,
				_op_cdb			exec_cdb,
				_OperandBase	*arg,		// pointer to the operand value
				LVBoolean		*err_f)
{
	_dbl_operand	opinfo;
	Bool32			itComplex;
	MgErr			err = noErr;

	itComplex		= FALSE;	// complex numbers
	opinfo.alloc	= FALSE;	// array is not allocated
	opinfo.erMsg	= NULL;		// no error

	// ### Determine properties of the operand
	// ==================================
	if (arg->type == OPTYPE_DBL) {
		opinfo.ResType	= OPTYPE_DBL;
		opinfo.nDims	= 0;
		opinfo.size1	= opinfo.size2 = 1;
		opinfo.scalar	= arg->num;
	}
	else {
		if (_prepare_operand( arg, &opinfo, &itComplex)) {
			opinfo.erMsg = "Invalid operand datatype";
			goto end_proc;
		}
	}
	// ### Call the executor function
	// ===================================
	if (itComplex)	err = exec_cdb( &opinfo );
	else			err = exec_dbl( &opinfo );

end_proc:
	// ### save the result datatype and scalar value
	arg->type = opinfo.ResType;
	arg->num  = opinfo.scalar;

	// =============================
	// ### If we allocated memory to calculate the resulting value,
	// ### copy the data to the result and release memory.
	// ### (it's possible if the argument and the result have different datatype, size or dimensionality.
	// -----------------------------
	// ### If no allocation done, the result is already on the place
	// =============================
	if (opinfo.alloc) {
		_save_array( &opinfo, &(arg->str));	// сохранить
		DSDisposePtr(opinfo.array);		// освободить
	}

	// ### if a runtime error occurred
	if (opinfo.erMsg) {
		err = CE_Error( ip, "%s", (LStrHandle)opinfo.erMsg, NULL );
		*err_f = LVTRUE;
	}
	return err;
}

// ============================================================================================
// Executes binary operations and functions of two arguments
// ============================================================================================
MgErr	op_opd2(_CE_Instance	*ip,
				_op_dbl			exec_dbl,
				_op_cdb			exec_cdb,
				_OperandBase	*arg1,		// pointer to the 1-st argument (left-hand operand) value
				_OperandBase	*arg2,		// pointer to the 2-nd argument (right-hand operand) value
				LVBoolean		*err_f)
{
	MgErr			err = noErr;
	_OperandBase	*res;		// pointer to the result
	_dbl_operand	in1, in2, out;
	Bool32			itComplex;

	itComplex = FALSE;			// complex numbers
	in1.alloc = in2.alloc = out.alloc = FALSE;	// arrays are not allocated
	out.erMsg = NULL;			// no error

	res  = arg1;		// left-hand operand is also the result

	// ### Determine properties of the 1-st operand
	// ==================================
	if (arg1->type == OPTYPE_DBL) {
		in1.ResType	= OPTYPE_DBL;
		in1.nDims	= 0;
		in1.size1	= in1.size2 = 1;
		in1.scalar	= arg1->num;
	}
	else {
		if (_prepare_operand( arg1, &in1, &itComplex))
			goto bad_operand;
	}
	// ### Determine properties of the 2-nd operand
	// ==================================
	if (arg2->type == OPTYPE_DBL) {
		in2.ResType	= OPTYPE_DBL;
		in2.nDims	= 0;
		in2.size1	= in2.size2 = 1;
		in2.scalar	= arg2->num;
	}
	else	if (_prepare_operand( arg2, &in2, &itComplex)) {
bad_operand:
		out.erMsg = "Invalid operand datatype";
		goto end_proc;
	}

	// ### Call the executor function
	// ===================================
	if (itComplex)	err = exec_cdb( &in1, &in2, &out);
	else			err = exec_dbl( &in1, &in2, &out);

	// ===================================
	// ### If we allocated memory to calculate the resulting value,
	// ### copy the data to the result and release memory.
	// ### (it's possible if the argument(s) and the result have different datatype, size or dimensionality.
	// -----------------------------
	// ### If no allocation done, the result is already on the place
	// ===================================
	res->num = out.scalar;
	if (out.ResType != OPTYPE_DBL)
		if (out.alloc)
			_save_array( &out, &(res->str));

end_proc:
	// ### save the result datatype
	res->type = out.ResType;

	// ### if a runtime error occurred
	if (out.erMsg) {
		err = CE_Error( ip, "%s", (LStrHandle)out.erMsg, NULL );
		*err_f = LVTRUE;
	}

	// ### release allocated memory
	if (in1.alloc)	DSDisposePtr(in1.array);
	if (in2.alloc)	DSDisposePtr(in2.array);
	if (out.alloc)	DSDisposePtr(out.array);

	return err;
}

// =================================================================================
// ### ATTENTION ###
// The tables below are sorted in the order of operation codes (Operators.h)
// =================================================================================
const	_OpsNames	op1_names[] =
{
//	op_name			,isAssign
//	----------------------------------------
	{ "'!'"			, FALSE	, _lnot_dbl	, ___noCpx_a1	}
,	{ "'~'"			, FALSE	, _bnot_dbl	, ___noCpx_a1	}
,	{ "(unary +)"	, FALSE	, _pos_dbl	, _pos_cdb		}
,	{ "(unary -)"	, FALSE	, _neg_dbl	, _neg_cdb		} 
// >>> #CE_3.0 2025-03-18
,	{ "'++var'"		,TRUE	, _inc_dbl	, ___noCpx_a1	} 
,	{ "'var++'"		,TRUE	, _inc_dbl	, ___noCpx_a1	}
,	{ "'--var'"		,TRUE	, _dec_dbl	, ___noCpx_a1	} 
,	{ "'var--'"		,TRUE	, _dec_dbl	, ___noCpx_a1	}
// <<< #CE_3.0 2025-03-18
};

const	_OpsNames	op2_names[] =
{
//	op_name		,isAssign
//	----------------------------------------
	{ "'*='"	,TRUE	, _mul_dbl	, _mul_cdb		} ,
	{ "'*'"		, FALSE	, _mul_dbl	, _mul_cdb		} ,
	{ "'/='"	,TRUE	, _div_dbl	, _div_cdb		} ,
	{ "'/'"		, FALSE	, _div_dbl	, _div_cdb		} ,
	{ "'%='"	,TRUE	, _mod_dbl	, ___noCpx_a2	} ,
	{ "'%'"		, FALSE	, _mod_dbl	, ___noCpx_a2	} ,
	{ "'+='"	,TRUE	, _add_dbl	, _add_cdb		} ,
	{ "'+'"		, FALSE	, _add_dbl	, _add_cdb		} ,
	{ "'-='"	,TRUE	, _sub_dbl	, _sub_cdb		} ,
	{ "'-'"		, FALSE	, _sub_dbl	, _sub_cdb		} ,

	{ "'<<='"	,TRUE	, _lshift_dbl	, ___noCpx_a2	} ,
	{ "'<<'"	, FALSE	, _lshift_dbl	, ___noCpx_a2	} ,
	{ "'<='"	, FALSE	, _lesseq_dbl	, ___noCpx_a2	} ,
	{ "'<'"		, FALSE	, _less_dbl	, ___noCpx_a2		} ,
	{ "'>>='"	,TRUE	, _rshift_dbl	, ___noCpx_a2	} ,
	{ "'>>'"	, FALSE	, _rshift_dbl	, ___noCpx_a2	} ,
	{ "'>='"	, FALSE	, _greateq_dbl	, ___noCpx_a2	} ,
	{ "'>'"		, FALSE	, _great_dbl	, ___noCpx_a2	} ,

	{ "'!='"	, FALSE	, NULL		, NULL		} ,
	{ "'=='"	, FALSE	, NULL		, NULL		} ,
	{ "'='"		,TRUE	, NULL		, NULL		} ,

	{ "'&&'"	, FALSE	, _land_dbl	, ___noCpx_a2	} ,
	{ "'&='"	,TRUE	, _and_dbl	, ___noCpx_a2	} ,
	{ "'&'"		, FALSE	, _and_dbl	, ___noCpx_a2	} ,
	{ "'||'"	, FALSE	, _lor_dbl	, ___noCpx_a2	} ,
	{ "'|='"	,TRUE	, _or_dbl	, ___noCpx_a2	} ,
	{ "'|'"		, FALSE	, _or_dbl	, ___noCpx_a2	} ,
	{ "'^='"	,TRUE	, _xor_dbl	, ___noCpx_a2	} ,
	{ "'^'"		, FALSE	, _xor_dbl	, ___noCpx_a2	} ,

	{ "','"		, FALSE	, NULL		, NULL		} ,

	//--- new for CE 2.0 ---
	{ "'**'"	, FALSE	, _pow_dbl	, _pow_cdb	} ,
	{ "'**='"	,TRUE	, _pow_dbl	, _pow_cdb	} ,
	{ "'^^'"	, FALSE	, _lxor_dbl	, ___noCpx_a2	} ,
	{ "':'"		, FALSE	, NULL		, NULL		} ,
};
