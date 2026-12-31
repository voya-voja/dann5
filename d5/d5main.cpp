// dllmain.cpp : Defines the entry point for the DLL application.
/*#include "pch.h"

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}
*/


// pybind11 � Seamless operability between C++11 and Python
// https://pybind11.readthedocs.io/en/stable/index.html
//
#include <pybind11/pybind11.h>

#include <ULint.h>

#include <Qbit.h>
#include <Qbool.h>
#include <Qbin.h>
#include <Qint.h>
#include <Qwhole.h>
#include <Qufixed.h> // REVIEW: fixed-point quantum types
#include <Qfixed.h>  // REVIEW: fixed-point quantum types

#include <Qfunc.h>

#include <Qstatement.h>
#include <Qexpr.h>
#include <Qassign.h>
#include <Qblock.h>
#include <Qroutine.h>
#include <Qbinder.h>

#include <Qevaluation.h>
#include <Qsolver.h>
#include <Qjoin.h>      // REVIEW: paging, step 2
#include <PageSolver.h> // REVIEW: paging, step 3
#include <Qcompiler.h>

#include <pybind11/stl.h>
#include <pybind11/functional.h> // REVIEW: no solver registered
#include <pybind11/operators.h>

using namespace dann5;

#define VERSION_INFO "3.0.0"

namespace py = pybind11;

// REVIEW_START: fixed-point quantum types
// Binds the arithmetic and comparison operators of a fixed-point type or
// expression T with an operand of type R on the right
template<class T, class R, class Cls>
void BindFixedOperand(Cls& cls)
{
	cls.def("__add__", [](const T& l, const R& r) { return l + r; }, py::is_operator())
		.def("__sub__", [](const T& l, const R& r) { return l - r; }, py::is_operator())
		.def("__mul__", [](const T& l, const R& r) { return l * r; }, py::is_operator())
		.def("__truediv__", [](const T& l, const R& r) { return l / r; }, py::is_operator())
		.def("__eq__", [](const T& l, const R& r) { return l == r; }, py::is_operator())
		.def("__ne__", [](const T& l, const R& r) { return l != r; }, py::is_operator())
		.def("__lt__", [](const T& l, const R& r) { return l < r; }, py::is_operator())
		.def("__le__", [](const T& l, const R& r) { return l <= r; }, py::is_operator())
		.def("__gt__", [](const T& l, const R& r) { return l > r; }, py::is_operator())
		.def("__ge__", [](const T& l, const R& r) { return l >= r; }, py::is_operator());
}

// Binds the reflected arithmetic operators of a fixed-point type or
// expression T with a Q whole or Q integer L on the left, e.g. w + x for a
// Qwhole w calls x.__radd__(w), which is w + x. (A reflected comparison
// needs no binding: Python calls x > w for w < x.)
template<class T, class L, class Cls>
void BindFixedReflected(Cls& cls)
{
	cls.def("__radd__", [](const T& r, const L& l) { return l + r; }, py::is_operator())
		.def("__rsub__", [](const T& r, const L& l) { return l - r; }, py::is_operator())
		.def("__rmul__", [](const T& r, const L& l) { return l * r; }, py::is_operator())
		.def("__rtruediv__", [](const T& r, const L& l) { return l / r; }, py::is_operator());
}

// Binds all operators of a fixed-point type or expression T
template<class T, class Cls>
void BindFixedOperators(Cls& cls)
{
	BindFixedOperand<T, Qufixed>(cls);
	BindFixedOperand<T, Qexpr<Qufixed>>(cls);
	BindFixedOperand<T, Qfixed>(cls);
	BindFixedOperand<T, Qexpr<Qfixed>>(cls);
	BindFixedOperand<T, Qwhole>(cls);
	BindFixedOperand<T, Qexpr<Qwhole>>(cls);
	BindFixedOperand<T, Qint>(cls);
	BindFixedOperand<T, Qexpr<Qint>>(cls);
	BindFixedReflected<T, Qwhole>(cls);
	BindFixedReflected<T, Qexpr<Qwhole>>(cls);
	BindFixedReflected<T, Qint>(cls);
	BindFixedReflected<T, Qexpr<Qint>>(cls);
}

// Binds r.truncating()._(value) / assign(value) of a fixed-point type T for
// a value of type R (Python can't overload =)
template<class T, class R, class Cls>
void BindNarrowing(Cls& cls)
{
	cls.def("_", [](const Narrowing<T>& self, const R& r) { return self = r; },
			"assigns the value truncated (rounded) to the target's fraction Q bits")
		.def("assign", [](const Narrowing<T>& self, const R& r) { return self = r; },
			"assigns the value truncated (rounded) to the target's fraction Q bits");
}

// Binds truncate(value, fraction) and round(value, fraction) for a
// fixed-point type or expression T
template<class T>
void BindTruncation(py::module_& m)
{
	m.def("truncate", [](const T& value, size_t fraction) { return dann5::truncate(value, fraction); },
		"the value truncated (rounded down) to 'fraction' fraction Q bits, e.g. truncate(x * y, 2) == p");
	m.def("round", [](const T& value, size_t fraction) { return dann5::round(value, fraction); },
		"the value rounded (half up) to 'fraction' fraction Q bits, e.g. round(x * y, 2) == p");
}

// Binds the compound assignments of a fixed-point type T with an operand R
template<class T, class R, class Cls>
void BindFixedCompound(Cls& cls)
{
	cls.def("__iadd__", [](const T& self, const R& r) { return self += r; }, py::is_operator())
		.def("__isub__", [](const T& self, const R& r) { return self -= r; }, py::is_operator())
		.def("__imul__", [](const T& self, const R& r) { return self *= r; }, py::is_operator())
		.def("__itruediv__", [](const T& self, const R& r) { return self /= r; }, py::is_operator());
}
// REVIEW_END

#ifdef _DEBUG
PYBIND11_MODULE(d5_d, m) {
#else
PYBIND11_MODULE(d5, m) {
#endif

#ifdef VERSION_INFO
    m.attr("__version__") = VERSION_INFO;
#else
    m.attr("__version__") = "dev";
#endif

    m.doc() = R"pbdoc(
        d5 plugin
        -----------------------

        .. currentmodule:: d5

        .. autosummary::
           :toctree: _generate
    )pbdoc";

	/*--- ULint.h definitions ---*/
	py::class_<ULint>(m, "ULint",
		R"pbdoc( Unsigned Long Integer supports manipulation of whole numbers
				 larger than operating system maximum, e.g. 64 bits.)pbdoc")
		.def(py::init<>())
		.def(py::init<const ULint&>())
		.def(py::init<unsigned long long>(),
			R"pbdoc( Constructs unsigned long integer object 
						 initialized with the unsigned long long value.)pbdoc")
		.def(py::init<string>(), "Constructs unsigned long integer object by converting a string argument using base 10.")
		.def(py::init<string, Byte>(), "Constructs unsigned long integer object by converting a string argument for given base.")

		.def("set", &ULint::set, "Sets bit at position 'at' to 1 if 'bit' is true, otherwise 0")

		.def("toString", &ULint::toString, "Converts unsigned long integer to string presentation for base 10")
		.def("toString", [](ULint& self, unsigned base) { return self.toString(base); }, "Converts unsigned long integer to string presentation for given base")
		.def("__str__", [](ULint& self) { return self.toString(); })
		.def("__repr__", [](ULint& self) { return self.toString(); })

		.def("noBytes", &ULint::noBytes, "Returns number of containing bytes.")
		.def("noBits", &ULint::noBits, "Returns number of containing bits.")

		.def("at", (unsigned char& (ULint::*)(size_t)) & ULint::at, "Returns a reference of a byte (unsigned char) at position 'at'")
		.def("at", (const unsigned char& (ULint::*)(size_t) const) & ULint::at, "Returns a constant reference of a byte (unsigned char) at position 'at'")

		.def("__setitem__", [](ULint& self, size_t index, unsigned char val) { self[index] = val; }, "Sets a a byte (unsigned char) at position 'index'")
		.def("__getitem__", [](ULint& self, size_t index) { return self[index]; }, "Returns a value of a byte (unsigned char) at position 'index'")

		/*** Assignment operattors ***/
		.def("_", static_cast<ULint & (ULint::*)(const ULint&)>(&ULint::operator=), "Assigns the value on the right to the variable on the left")
		.def("assign", static_cast<ULint & (ULint::*)(const ULint&)>(&ULint::operator=), "Assigns the value on the right to the variable on the left")

		.def(py::self >>= size_t(), "Shifts the value to right by the number of bits specified by the right operand and then assigns the result to the variable on the left.")
		.def(py::self <<= size_t(), "Shifts the value to left by the number of bits specified by the right operand and then assigns the result to the variable on the left.")

		.def(py::self += py::self, "First adds the current value of the variable on left to the value on the right and then assigns the result to the variable on the left.")
		.def(py::self -= py::self, "First subtracts the value on the right from the current value of the variable on left and then assign the result to the variable on the left.")
		.def(py::self *= py::self, "First multiplies the current value of the variable on left to the value on the right and then assign the result to the variable on the left.")
		.def(py::self /= py::self, "First divides the current value of the variable on left by the value on the right and then assign the result to the variable on the left.")
		.def(py::self %= py::self, "First calculates mode of the current value of the variable on left by the value on the right and then assign the result to the variable on the left.")

		/*** Bitwise operattors ***/
		.def(py::self >> size_t(), "Shifts the value to right by the number of bits specified by the right operand.")
		.def(py::self << size_t(), "Shifts the value to left by the number of bits specified by the right operand.")

		/*** Arithmetic operattors ***/
		.def(py::self + py::self, "Returns addition of two operands.")
		.def(py::self - py::self, "Returns subtraction of second operand from the first.")
		.def(py::self * py::self, "Returns multiplication of two operands.")
		.def(py::self / py::self, "Returns division of the first operand by the second operand.")
		.def(py::self % py::self, "Returns calculated mode, i.e. returns the remainder an integer division of first operand by the second operand.")

		/*** Relational operattors ***/
		.def(py::self == py::self, "Checks if both operands are equal.")
		.def(py::self != py::self, "Checks if both operands are not equal.")
		.def(py::self > py::self, "Checks if first operand is greater than the second operand.")
		.def(py::self >= py::self, "Checks if first operand is greater than or equal to the second operand.")
		.def(py::self < py::self, "Checks if first operand is lesser than the second operand.")
		.def(py::self <= py::self, "Checks if first operand is lesser than or equal to the second operand.");


	/*--- Qvalue.h definitions ---*/
	m.def("Qvalue", []() { return char(); }, R"pbdoc( Q value is unsigned char. Valid values are {0, 1, S(uperposition)}.)pbdoc");

	m.def("Superposition", []() { return cSuperposition; }, R"pbdoc(Default quantum superposition value. 
		Though any Q bit value except 0 and 1 will be considered superposition.)pbdoc");

	py::class_<Qvalues>(m, "Qvalues", R"pbdoc(An array of Quantum values)pbdoc");

	/*--- Qstatement.h definitions ---*/
	py::class_<Qstatement, Qstatement::Sp>(m, "Qstatement",
		R"pbdoc( Quantum statement is a coupling of a Q expression with Q variables as arguments)pbdoc")

		.def("add", &Qstatement::add,
			"Add a quantum evaluation to this quantum expression.")
		.def("solve", &Qstatement::solve,
			"Solve this Q expression and return a string with all solutions")
		.def("reset", &Qstatement::reset, "Clear all solution samples");

	/*--- Qexpr.h definitions ---*/
	py::class_<Qexpression, Qexpression::Sp, Qstatement>(m, "Qexpression",
		R"pbdoc( Quantum expression of arithmetic Q operations with Q defined
				 symbols as operands)pbdoc")
		.def("root", static_cast<Qop & (Qexpression::*)()>(&Qexpression::root),
			"returns a reference to the Q expression root Q operaton")
		.def("rootDef", static_cast<Qdef & (Qexpression::*)()>(&Qexpression::rootDef),
			"returns a reference to the Q expression root Q definition")

		.def("noqbs", &Qexpression::noqbs,
			"Returns the number of Q bits that the Q expression holds")

		.def("compile", &Qexpression::compile,
			"Compiles this Q expression to generate quantum solver code")

		.def("toString", &Qexpression::toString,
			"returns string presentation of this Q expression object")
		.def("toString", [](Qexpression& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qexpression& self) { return self.toString(); })
		.def("__str__", [](Qexpression& self) { return self.toString(); })
		.def("__repr__", [](Qexpression& self) { return self.toString(); })

		.def("add", &Qexpression::add,
			"Add a quantum evaluation to this quantum expression.")
		.def("solutions", &Qexpression::solutions,
			"For existing samples, returns a string with all solutions of this Q expression")
		.def("solve", &Qexpression::solve,
			"Solve this Q expression and return a string with all solutions")
		.def("compute", &Qexpression::compute,
			"Returns computed sample set with all solutions for the Q expression logic")
		.def("reset", &Qexpression::reset, "Clear all solution samples");


	/*=== QbitExpr ===*/
	py::class_<Qexpr<Qbit>, Qexpr<Qbit>::Sp, Qexpression>(m, "QbitExpr",
		R"pbdoc( Instantiation of quantum bit expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qop::Sp&>())
		.def(py::init<const Qexpr<Qbit>&>())

		/*** Bitwise ***/
		.def(~py::self, "instantiate Q bit expression with inversion logic, e.g. for Qbit with id 'x' the expression is '~x' != 'x'")

		.def(py::self & py::self, "instantiate Q expression with and logic, e.g. for Qbit with id 'x' and 'y' the expression is 'x' & 'y'")
		.def(py::self & Qbit(), "instantiate Q expression with and logic, e.g. for Qbit id 'x' and [right] object the expression is 'x' & [right]")

		.def("nand", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qbit&) const>(&Qexpr<Qbit>::nand), "instantiate Q expression with nand logic, e.g. for Qbit with id 'x' and 'y' the expression is !('x' & 'y')")
		.def("nand", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qexpr<Qbit>&) const>(&Qexpr<Qbit>::nand), "instantiate Q expression with nand logic, e.g. for Qbit id 'x' and [right] object the expression is !('x' & [right])")

		.def(py::self | py::self, "instantiate Q expression with or logic, e.g. for Qbit with id 'x' and 'y' the expression is 'x' | 'y'")
		.def(py::self | Qbit(), "instantiate Q expression with or logic, e.g. for Qbit id 'x' and [right] object the expression is 'x' | [right]")

		.def("nor", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qbit&) const>(&Qexpr<Qbit>::nor), "instantiate Q expression with nor logic, e.g. for Qbit with id 'x' and 'y' the expression is !('x' | 'y')")
		.def("nor", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qexpr<Qbit>&) const>(&Qexpr<Qbit>::nor), "instantiate Q expression with nor logic, e.g. for Qbit id 'x' and [right] object the expression is !('x' | [right])")

		.def("unlike", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qbit&) const>(&Qexpr<Qbit>::unlike), "instantiate Q expression with unlike logic, e.g. for Qexpr with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def("unlike", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qexpr<Qbit>&) const>(&Qexpr<Qbit>::unlike), "instantiate Q expression with unlike logic, e.g. for Qexpr id 'x' and [right] object the expression is 'x' ^ [right]")
		.def(py::self ^ Qbit(), "instantiate Q expression with xor logic, e.g. for Qexpr with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def(py::self ^ py::self, "instantiate Q expression with xor logic, e.g. for Qexpr id 'x' and [right] object the expression is 'x' ^ [right]")

		.def("alike", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qbit&) const>(&Qexpr<Qbit>::alike), "instantiate Q expression with alike logic, e.g. for Qexpr with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("alike", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qexpr<Qbit>&) const>(&Qexpr<Qbit>::alike), "instantiate Q expression with alike logic, e.g. for Qexpr id 'x' and [right] object the expression is !('x' ^ [right])")
		.def("nxor", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qbit&) const>(&Qexpr<Qbit>::nxor), "instantiate Q expression with nxor logic, e.g. for Qexpr with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("nxor", static_cast<Qexpr<Qbit>(Qexpr<Qbit>::*)(const Qexpr<Qbit>&) const>(&Qexpr<Qbit>::nxor), "instantiate Q expression with nxor logic, e.g. for Qexpr id 'x' and [right] object the expression is !('x' ^ [right])")

		/*** Comparison ***/
		.def(py::self == Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]")

		.def(py::self > Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' > 'y'")
		.def(py::self > py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' > [right root]")

		.def(py::self >= Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' >= 'y'")
		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' >= [right root]")

		.def(py::self < Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' < 'y'")
		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' < [right root]")

		.def(py::self <= Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' <= 'y'")
		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' <= [right root]");


	/*=== QboolExpr ===*/
	py::class_<Qexpr<Qbool>, Qexpr<Qbool>::Sp, Qexpression>(m, "QboolExpression",
		R"pbdoc( Instantiation of quantum boolean expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qop::Sp&>())
		.def(py::init<const Qexpr<Qbool>&>())

		/*** Logical ***/
		.def(~py::self, "instantiate Q boolean expression with inversion logic, e.g. for Qbool with id 'x' the expression is '!x' != 'x'")

		.def(py::self & Qbool(), "instantiate Q expression with and logic, e.g. for Qexpr with id 'x' and 'y' the expression is 'x' & 'y'")
		.def(py::self & py::self, "instantiate Q expression with and logic, e.g. for Qexpr id 'x' and [right] object the expression is 'x' & [right]")

		.def(py::self | Qbool(), "instantiate Q expression with or logic, e.g. for Qexpr with id 'x' and 'y' the expression is 'x' | 'y'")
		.def(py::self | py::self, "instantiate Q expression with or logic, e.g. for Qexpr id 'x' and [right] object the expression is 'x' | [right]")

		.def("unlike", static_cast<Qexpr<Qbool>(Qexpr<Qbool>::*)(const Qbool&) const>(&Qexpr<Qbool>::unlike), "instantiate Q expression with unlike logic, e.g. for Qexpr with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def("unlike", static_cast<Qexpr<Qbool>(Qexpr<Qbool>::*)(const Qexpr<Qbool>&) const>(&Qexpr<Qbool>::unlike), "instantiate Q expression with unlike logic, e.g. for Qexpr id 'x' and [right] object the expression is 'x' ^ [right]")
		.def(py::self ^ Qbool(), "instantiate Q expression with xor logic, e.g. for Qexpr with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def(py::self ^ py::self, "instantiate Q expression with xor logic, e.g. for Qexpr id 'x' and [right] object the expression is 'x' ^ [right]")

		.def("alike", static_cast<Qexpr<Qbool>(Qexpr<Qbool>::*)(const Qbool&) const>(&Qexpr<Qbool>::alike), "instantiate Q expression with alike logic, e.g. for Qexpr with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("alike", static_cast<Qexpr<Qbool>(Qexpr<Qbool>::*)(const Qexpr<Qbool>&) const>(&Qexpr<Qbool>::alike), "instantiate Q expression with alike logic, e.g. for Qexpr id 'x' and [right] object the expression is !('x' ^ [right])")
		.def("nxor", static_cast<Qexpr<Qbool>(Qexpr<Qbool>::*)(const Qbool&) const>(&Qexpr<Qbool>::nxor), "instantiate Q expression with nxor logic, e.g. for Qexpr with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("nxor", static_cast<Qexpr<Qbool>(Qexpr<Qbool>::*)(const Qexpr<Qbool>&) const>(&Qexpr<Qbool>::nxor), "instantiate Q expression with nxor logic, e.g. for Qexpr id 'x' and [right] object the expression is !('x' ^ [right])")

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qbool with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qbool(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qbool with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qbool(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]");


	/*=== QbinExpr ===*/
	py::class_<Qexpr<Qbin>, Qexpr<Qbin>::Sp, Qexpression>(m, "QbinExpr",
		R"pbdoc( Instantiation of quantum binary expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qop::Sp&>())
		.def(py::init<const Qexpr<Qbin>&>())

		/*** Bitwise ***/
		.def(~py::self, "instantiate Q bit expression with inversion logic, e.g. for Qbin with id 'x' the expression is '~x' != 'x'")

		.def(py::self & py::self, "instantiate Q expression with and logic, e.g. for Qbin with id 'x' and 'y' the expression is 'x' & 'y'")
		.def(py::self & Qbin(), "instantiate Q expression with and logic, e.g. for Qbin id 'x' and [right] object the expression is 'x' & [right]")

		.def("nand", static_cast<Qexpr<Qbin>(Qexpr<Qbin>::*)(const Qbin&) const>(&Qexpr<Qbin>::nand), "instantiate Q expression with nand logic, e.g. for Qbin with id 'x' and 'y' the expression is !('x' & 'y')")
		.def("nand", static_cast<Qexpr<Qbin>(Qexpr<Qbin>::*)(const Qexpr<Qbin>&) const>(&Qexpr<Qbin>::nand), "instantiate Q expression with nand logic, e.g. for Qbin id 'x' and [right] object the expression is !('x' & [right])")

		.def(py::self | py::self, "instantiate Q expression with or logic, e.g. for Qbin with id 'x' and 'y' the expression is 'x' | 'y'")
		.def(py::self | Qbin(), "instantiate Q expression with or logic, e.g. for Qbin id 'x' and [right] object the expression is 'x' | [right]")

		.def("nor", static_cast<Qexpr<Qbin>(Qexpr<Qbin>::*)(const Qbin&) const>(&Qexpr<Qbin>::nor), "instantiate Q expression with nor logic, e.g. for Qbin with id 'x' and 'y' the expression is !('x' | 'y')")
		.def("nor", static_cast<Qexpr<Qbin>(Qexpr<Qbin>::*)(const Qexpr<Qbin>&) const>(&Qexpr<Qbin>::nor), "instantiate Q expression with nor logic, e.g. for Qbin id 'x' and [right] object the expression is !('x' | [right])")


		.def(py::self ^ py::self, "instantiate Q expression with xor logic, e.g. for Qbin with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def(py::self ^ Qbin(), "instantiate Q expression with xor logic, e.g. for Qbin id 'x' and [right] object the expression is 'x' ^ [right]")

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qbin with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qbin(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qbin with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qbin(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]");


	/*=== QwholeExpr ===*/
	py::class_<Qexpr<Qwhole>, Qexpr<Qwhole>::Sp, Qexpression>(m, "QwholeExpr",
		R"pbdoc( Instantiation of quantum whole expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qop::Sp&>())
		.def(py::init<const Qexpr<Qwhole>&>())

		/*** Bitwise ***/
		.def(~py::self, "instantiate Q bit expression with inversion logic, e.g. for Qwhole with id 'x' the expression is '~x' != 'x'")

		.def(py::self & py::self, "instantiate Q expression with and logic, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' & 'y'")
		.def(py::self & Qwhole(), "instantiate Q expression with and logic, e.g. for Qwhole id 'x' and [right] object the expression is 'x' & [right]")

		.def("nand", static_cast<Qexpr<Qwhole>(Qexpr<Qwhole>::*)(const Qwhole&) const>(&Qexpr<Qwhole>::nand), "instantiate Q expression with nand logic, e.g. for Qwhole with id 'x' and 'y' the expression is !('x' & 'y')")
		.def("nand", static_cast<Qexpr<Qwhole>(Qexpr<Qwhole>::*)(const Qexpr<Qwhole>&) const>(&Qexpr<Qwhole>::nand), "instantiate Q expression with nand logic, e.g. for Qwhole id 'x' and [right] object the expression is !('x' & [right])")

		.def(py::self | py::self, "instantiate Q expression with or logic, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' | 'y'")
		.def(py::self | Qwhole(), "instantiate Q expression with or logic, e.g. for Qwhole id 'x' and [right] object the expression is 'x' | [right]")

		.def("nor", static_cast<Qexpr<Qwhole>(Qexpr<Qwhole>::*)(const Qwhole&) const>(&Qexpr<Qwhole>::nor), "instantiate Q expression with nor logic, e.g. for Qwhole with id 'x' and 'y' the expression is !('x' | 'y')")
		.def("nor", static_cast<Qexpr<Qwhole>(Qexpr<Qwhole>::*)(const Qexpr<Qwhole>&) const>(&Qexpr<Qwhole>::nor), "instantiate Q expression with nor logic, e.g. for Qwhole id 'x' and [right] object the expression is !('x' | [right])")


		.def(py::self^ py::self, "instantiate Q expression with xor logic, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def(py::self^ Qwhole(), "instantiate Q expression with xor logic, e.g. for Qwhole id 'x' and [right] object the expression is 'x' ^ [right]")

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' != [right root]")

		.def(py::self > py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' > 'y'")
		.def(py::self > Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' > [right root]")

		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' >= 'y'")
		.def(py::self >= Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' >= [right root]")

		.def(py::self < py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' < 'y'")
		// REVIEW: was bound as >= (copy-paste)
		//.def(py::self >= Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' < [right root]")
		.def(py::self < Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' < [right root]")

		.def(py::self <= py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' <= 'y'")
		// REVIEW: was bound as >= (copy-paste)
		//.def(py::self >= Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' <= [right root]")
		.def(py::self <= Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' <= [right root]")

		/*** Arithmetic ***/
		.def(py::self + py::self, "instantiate Q expression with and logic, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' + 'y'")
		.def(py::self + Qwhole(), "instantiate Q expression with and logic, e.g. for Qwhole expression with id 'x' and [right] Qwhole object the expression is 'x' + [right]")

		.def(py::self - py::self, "instantiate Q expression with or logic, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' - 'y'")
		.def(py::self - Qwhole(), "instantiate Q expression with or logic, e.g. for Qwhole expression with id 'x' and [right] Qwhole object the expression is 'x' - [right]")

		.def(py::self * py::self, "instantiate Q expression with or logic, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' * 'y'")
		.def(py::self * Qwhole(), "instantiate Q expression with or logic, e.g. for Qwhole expression with id 'x' and [right] Qwhole object the expression is 'x' * [right]")

		.def(py::self / py::self, "instantiate Q expression with or logic, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' * 'y'")
		.def(py::self / Qwhole(), "instantiate Q expression with or logic, e.g. for Qwhole expression with id 'x' and [right] Qwhole object the expression is 'x' * [right]");


	/*=== QintExpr ===*/
	py::class_<Qexpr<Qint>, Qexpr<Qint>::Sp, Qexpression>(m, "QintExpr",
		R"pbdoc( Instantiation of quantum whole expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qop::Sp&>())
		.def(py::init<const Qexpr<Qint>&>())

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' != [right root]")

		.def(py::self > py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' > 'y'")
		.def(py::self > Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' > [right root]")

		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' >= 'y'")
		.def(py::self >= Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' >= [right root]")

		.def(py::self < py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' < 'y'")
		// REVIEW: was bound as >= (copy-paste)
		//.def(py::self >= Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' < [right root]")
		.def(py::self < Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' < [right root]")

		.def(py::self <= py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' <= 'y'")
		// REVIEW: was bound as >= (copy-paste)
		//.def(py::self >= Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' <= [right root]")
		.def(py::self <= Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' <= [right root]")

		/*** Arithmetic ***/
		.def(py::self + py::self, "instantiate Q expression with and logic, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' + 'y'")
		.def(py::self + Qint(), "instantiate Q expression with and logic, e.g. for Qint expression with id 'x' and [right] Qint object the expression is 'x' + [right]")

		.def(py::self - py::self, "instantiate Q expression with or logic, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' - 'y'")
		.def(py::self - Qint(), "instantiate Q expression with or logic, e.g. for Qint expression with id 'x' and [right] Qint object the expression is 'x' - [right]")

		.def(py::self* py::self, "instantiate Q expression with or logic, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' * 'y'")
		.def(py::self* Qint(), "instantiate Q expression with or logic, e.g. for Qint expression with id 'x' and [right] Qint object the expression is 'x' * [right]")

		.def(py::self / py::self, "instantiate Q expression with or logic, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' * 'y'")
		.def(py::self / Qint(), "instantiate Q expression with or logic, e.g. for Qint expression with id 'x' and [right] Qint object the expression is 'x' * [right]");

	/*--- Qassign.h definitions ---*/
	py::class_<Qassignment, Qassignment::Sp, Qstatement>(m, "Qassignment",
		R"pbdoc( Quantum assignment of an expression to a result)pbdoc")
		.def("_", &Qassignment::assign, "Assign a Q expression to Q defintion assignee. Use without inputs to remove (one or boath) Q assignment members")
		.def("assign", &Qassignment::assign, "Assign a Q expression to Q defintion assignee. Use without inputs to remove (one or boath) Q assignment members")

		.def("expression", static_cast<const Qexpression::Sp & (Qassignment::*)() const>(&Qassignment::expression), "returns a reference to the assignment's Q expression")
		.def("expression", static_cast<void (Qassignment::*)(const Qexpression::Sp&)>(&Qassignment::expression), "set assignment's new Q expression")

		.def("noqbs", &Qassignment::noqbs, "Returns the number of Q bits that the Q assignment holds")

		.def("compile", &Qassignment::compile,
			"Compiles this quantum assignment to generate quantum solver code")

		.def("toString", &Qassignment::toString, "returns string presentation of this Q assignment object")
		.def("toString", [](Qassignment& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qassignment& self) { return self.toString(); })
		.def("__str__", [](Qassignment& self) { return self.toString(); })
		.def("__repr__", [](Qassignment& self) { return self.toString(); })

		.def("add", &Qassignment::add, "Add a quantum evaluation to this Q assignment.")
		.def("solutions", &Qassignment::solutions, "For existing samples, returns a string with all solutions of this Q assignment")
		.def("solve", &Qassignment::solve, "Solve this Q assignment and return a string with all solutions")
		.def("compute", &Qassignment::compute, "Returns computed sample set with all solutions for the Q assignment logic")
		.def("reset", &Qassignment::reset, "Clear all solution samples");


	/*=== QbitAssign ===*/
	py::class_<Qassign<Qbit>, Qassign<Qbit>::Sp, Qassignment>(m, "QbitAssign",
		R"pbdoc( Instantiation of quantum bit expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qbit&>())
		.def(py::init<const Qbit&, const Qexpr<Qbit>&>())
		.def(py::init<const Qassign<Qbit>&>())

		.def("assignee", [](Qassign<Qbit>& self) { return *dynamic_pointer_cast<Qbit>(self.assignee()); }, "returns a reference to the Qbit assignee")
		.def("assignee", [](Qassign<Qbit>& self, const Qbit& assgn) { return self.assignee(assgn.clone()); }, "set a new assignee Qbit assignee")

		/*** Comparison ***/
		.def(py::self == Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]")

		.def(py::self > Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' > 'y'")
		.def(py::self > py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' > [right root]")

		.def(py::self >= Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' >= 'y'")
		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' >= [right root]")

		.def(py::self < Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' < 'y'")
		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' < [right root]")

		.def(py::self <= Qbit(), "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' <= 'y'")
		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' <= [right root]");


	/*=== QboolAssign ===*/
	py::class_<Qassign<Qbool>, Qassign<Qbool>::Sp, Qassignment>(m, "QboolAssign",
		R"pbdoc( Instantiation of quantum bool expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qbool&>())
		.def(py::init<const Qbool&, const Qexpr<Qbool>&>())
		.def(py::init<const Qassign<Qbool>&>())

		.def("assignee", [](Qassign<Qbool>& self) { return *dynamic_pointer_cast<Qbool>(self.assignee()); })

		.def("assignee", [](Qassign<Qbool>& self) { return *dynamic_pointer_cast<Qbool>(self.assignee()); }, "returns a reference to the Qbool assignee")
		.def("assignee", [](Qassign<Qbool>& self, const Qbool& assgn) { return self.assignee(assgn.clone()); }, "set a new assignee Qbool assignee")

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qbool with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qbool(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qbool with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qbool(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]");


	/*=== QbinAssign ===*/
	py::class_<Qassign<Qbin>, Qassign<Qbin>::Sp, Qassignment>(m, "QbinAssign",
		R"pbdoc( Instantiation of quantum bin expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qbin&>())
		.def(py::init<const Qbin&, const Qexpr<Qbin>&>())
		.def(py::init<const Qassign<Qbin>&>())

		.def("assignee", [](Qassign<Qbin>& self) { return *dynamic_pointer_cast<Qbin>(self.assignee()); }, "returns a reference to the Qbin assignee")
		.def("assignee", [](Qassign<Qbin>& self, const Qbin& assgn) { return self.assignee(assgn.clone()); }, "set a new assignee Qbin assignee")

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qbin with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qbin(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qbin with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qbin(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]");


	/*=== QwholeAssign ===*/
	py::class_<Qassign<Qwhole>, Qassign<Qwhole>::Sp, Qassignment>(m, "QwholeAssign",
		R"pbdoc( Instantiation of quantum whole expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qwhole&>())
		.def(py::init<const Qwhole&, const Qexpr<Qwhole>&>())
		.def(py::init<const Qassign<Qwhole>&>())

		.def("assignee", [](Qassign<Qwhole>& self) { return *dynamic_pointer_cast<Qwhole>(self.assignee()); }, "returns a reference to the Qwhole assignee")
		.def("assignee", [](Qassign<Qwhole>& self, const Qwhole& assgn) { return self.assignee(assgn.clone()); }, "set a new assignee Qwhole assignee")

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' != [right root]")

		.def(py::self > py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' > 'y'")
		.def(py::self > Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' > [right root]")

		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' >= 'y'")
		.def(py::self >= Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' >= [right root]")

		.def(py::self < py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' < 'y'")
		// REVIEW: was bound as >= (copy-paste)
		//.def(py::self >= Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' < [right root]")
		.def(py::self < Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' < [right root]")

		.def(py::self <= py::self, "instantiate Q comparison expression, e.g. for Qwhole expression with id 'x' and 'y' the expression is 'x' <= 'y'")
		// REVIEW: was bound as >= (copy-paste)
		//.def(py::self >= Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' <= [right root]");
		.def(py::self <= Qwhole(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qwhole the expression is 'x' <= [right root]");


	/*=== QintAssign ===*/
	py::class_<Qassign<Qint>, Qassign<Qint>::Sp, Qassignment>(m, "QintAssign",
		R"pbdoc( Instantiation of quantum whole expression)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qint&>())
		.def(py::init<const Qint&, const Qexpr<Qint>&>())
		.def(py::init<const Qassign<Qint>&>())

		.def("assignee", [](Qassign<Qint>& self) { return *dynamic_pointer_cast<Qint>(self.assignee()); }, "returns a reference to the Qint assignee")
		.def("assignee", [](Qassign<Qint>& self, const Qint& assgn) { return self.assignee(assgn.clone()); }, "set a new assignee Qint assignee")

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' != [right root]")

		.def(py::self > py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' > 'y'")
		.def(py::self > Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' > [right root]")

		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' >= 'y'")
		.def(py::self >= Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' >= [right root]")

		.def(py::self < py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' < 'y'")
		// REVIEW: was bound as >= (copy-paste)
		//.def(py::self >= Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' < [right root]")
		.def(py::self < Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' < [right root]")

		.def(py::self <= py::self, "instantiate Q comparison expression, e.g. for Qint expression with id 'x' and 'y' the expression is 'x' <= 'y'")
		// REVIEW: was bound as >= (copy-paste)
		//.def(py::self >= Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' <= [right root]");
		.def(py::self <= Qint(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] Qint the expression is 'x' <= [right root]");

	/*--- Qblock.h definitions---*/
	py::class_<Qblock, Qblock::Sp, Qstatement>(m, "Qblock",
		R"pbdoc( A Q block is a lexical structure of quantum code, which is grouped
				 together. Qblock consist of one or more quantum statements. Qblock 
				 is a quantum statement, too, permitting block-structured quantum 
				 programming through the creation of blocks nested within other 
				 blocks)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qblock&>())

		.def("noqbs", &Qblock::noqbs,
			"Returns the number of Q bits that the Q block holds")

		.def("compile", &Qblock::compile,
			"Compiles this quantum block to generate quantum solver code")

		.def("toString", &Qblock::toString,
			"returns string presentation of this Q block object")
		.def("toString", [](Qblock& o, bool decomposed)
			{ return o.toString(decomposed); })
		.def("toString", [](Qblock& o) { return o.toString(); })
		.def("__str__", [](Qblock& o) { return o.toString(); })
		.def("__repr__", [](Qblock& o) { return o.toString(); })

		.def("add", &Qblock::add,
			"Add a quantum evaluation to this Q block.")
		.def("solutions", &Qblock::solutions,
			"For existing samples, returns a string with all solutions of this Q block")
		.def("solve", &Qblock::solve,
			"Solve this Q block and return a string with all solutions")
		.def("compute", &Qblock::compute,
			"Returns computed sample set with all solutions for the Q block logic")
		.def("reset", &Qblock::reset, "Clear all solution samples")

		.def(py::self << Qexpr<Qbit>())
		.def(py::self << Qexpr<Qbool>())
		.def(py::self << Qexpr<Qbin>())
		.def(py::self << Qexpr<Qwhole>())
		.def("_", [](Qblock& self, const Qexpr<Qwhole>& right)
			{ self << right; return self; })
		// REVIEW_START: Q integers in blocks, routines and functions
		.def(py::self << Qexpr<Qint>())
		.def("_", [](Qblock& self, const Qexpr<Qint>& right)
			{ self << right; return self; })
		// REVIEW_END
		// REVIEW_START: fixed-point quantum types
		.def(py::self << Qexpr<Qufixed>())
		.def("_", [](Qblock& self, const Qexpr<Qufixed>& right)
			{ self << right; return self; })
		.def(py::self << Qexpr<Qfixed>())
		.def("_", [](Qblock& self, const Qexpr<Qfixed>& right)
			{ self << right; return self; })
		// REVIEW_END

		.def(py::self << Qassign<Qbit>())
		.def(py::self << Qassign<Qbool>())
		.def(py::self << Qassign<Qbin>())
		.def(py::self << Qassign<Qwhole>())
		.def("_", [](Qblock& self, const Qassign<Qwhole>& right)
			{ self << right; return self; })
		// REVIEW_START: Q integers in blocks, routines and functions
		.def(py::self << Qassign<Qint>())
		.def("_", [](Qblock& self, const Qassign<Qint>& right)
			{ self << right; return self; })
		// REVIEW_END
		// REVIEW_START: fixed-point quantum types
		.def(py::self << Qassign<Qufixed>())
		.def("_", [](Qblock& self, const Qassign<Qufixed>& right)
			{ self << right; return self; })
		.def(py::self << Qassign<Qfixed>())
		.def("_", [](Qblock& self, const Qassign<Qfixed>& right)
			{ self << right; return self; })
		// REVIEW_END
		
		.def(py::self << Qblock())
		.def(py::self << Qroutine())
		;


	/*--- Qdef.h definitions---*/
	m.def("AllBits", []() { return cAllBits; },
		R"pbdoc(A constant indicating all Q bits should be processed.)pbdoc");

	/*
		py::class_<Qdef>(m, "Qdef",
			R"pbdoc( Quantum definition of a definition defines Q bit definition names in a vector)pbdoc")
			.def(py::init<>())
			.def(py::init<const Qdef&>())
			.def(py::init<Index>())
			.def(py::init<Index, const std::string&>())
			.def("nobs", &Qdef::noqbs)
			.def(py::self + py::self)
			.def(py::self * py::self);
	*/
	/*--- Qbit.h definitions ---*/
	py::class_<Qbit, std::shared_ptr<Qbit> >(m, "Qbit",
		R"pbdoc( Quantum bit is in superposition state for any value 
				 except 0 and 1)pbdoc")

		.def(py::init<>())
		.def(py::init<const Qbit&>())
		.def(py::init<const string&>())
		.def(py::init<const string&, Qvalue>())

		.def("id", static_cast<void(Qbit::*)(const string&)>(&Qbit::id), "sets ID")
		.def("id", static_cast<string(Qbit::*)() const>(&Qbit::id), "const get ID")
		.def("noqbs", &Qbit::noqbs, "always returns 1")
		.def("value", static_cast<void(Qbit::*)(Qvalue)>(&Qbit::value), "sets Qvalue")
		.def("value", static_cast<Qvalue(Qbit::*)()>(&Qbit::value), "get Qvalue")
		.def("value", static_cast<Qvalue(Qbit::*)() const>(&Qbit::value), "const get Qvalue")

		.def("toString", &Qbit::toString, "returns string presentation of this Q bit object")
		.def("toString", [](Qbit& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qbit& self) { return self.toString(); })
		.def("__str__", [](Qbit& self) { return self.toString(); })
		.def("__repr__", [](Qbit& self) { return self.toString(); })

		.def("add", &Qbit::add, "adds solutions to this object")
		.def("solution", &Qbit::solution, "returns a solution for this object identified by id")

		/*** Assignments ***/
		.def("_", static_cast<Qassign<Qbit>(Qbit::*)(const Qbit&) const>(&Qbit::operator=),
			"assigns a value of right Q bit to this Q bit")
		.def("assign", static_cast<Qassign<Qbit>(Qbit::*)(const Qbit&) const>(&Qbit::operator=),
			"assigns a value of right Q bit to this Q bit")
		.def("_", static_cast<Qassign<Qbit>(Qbit::*)(const Qexpr<Qbit>&) const>(&Qbit::operator=),
			"assignment of an Q expression creates a Q bit assignment where this Q bit is an assignee")
		.def("assign", static_cast<Qassign<Qbit>(Qbit::*)(const Qexpr<Qbit>&) const>(&Qbit::operator=),
			"assignment of an Q expression creates a Q bit assignment where this Q bit is an assignee")


		/*** Compound Assignments ***/
		.def(py::self &= py::self,
			"change value of this object as result of and operation between this and right Q bit")
		.def(py::self &= Qexpr<Qbit>(),
			"'and assignment' of an Q expression creates a following Q bit assignment [this] = [this] & [right]")

		.def(py::self |= py::self,
			"change value of this object as result of or operation between this and right Q bit")
		.def(py::self |= Qexpr<Qbit>(),
			"'or assignment' of an Q expression creates a following Q bit assignment [this] = [this] | [right]")

		.def(py::self ^= py::self,
			"change value of this object as result of xor operation between this and right Q bit")
		.def(py::self ^= Qexpr<Qbit>(),
			"'xor assignment' of an Q expression creates a following Q bit assignment [this] = [this] ^ [right]")

		/*** Bitwise ***/
		.def(~py::self, "instantiate Q bit expression with inversion logic, e.g. for Qbit with id 'x' the expression is '!x' != 'x'")

		.def(py::self & py::self, "instantiate Q expression with and logic, e.g. for Qbit with id 'x' and 'y' the expression is 'x' & 'y'")
		.def(py::self & Qexpr<Qbit>(), "instantiate Q expression with and logic, e.g. for Qbit id 'x' and [right] object the expression is 'x' & [right]")

		.def("nand", static_cast<Qexpr<Qbit>(Qbit::*)(const Qbit&) const>(&Qbit::nand), "instantiate Q expression with nand logic, e.g. for Qbit with id 'x' and 'y' the expression is !('x' & 'y')")
		.def("nand", static_cast<Qexpr<Qbit>(Qbit::*)(const Qexpr<Qbit>&) const>(&Qbit::nand), "instantiate Q expression with nand logic, e.g. for Qbit id 'x' and [right] object the expression is !('x' & [right])")

		.def(py::self | py::self, "instantiate Q expression with or logic, e.g. for Qbit with id 'x' and 'y' the expression is 'x' | 'y'")
		.def(py::self | Qexpr<Qbit>(), "instantiate Q expression with or logic, e.g. for Qbit id 'x' and [right] object the expression is 'x' | [right]")

		.def("nor", static_cast<Qexpr<Qbit>(Qbit::*)(const Qbit&) const>(&Qbit::nor), "instantiate Q expression with nor logic, e.g. for Qbit with id 'x' and 'y' the expression is !('x' | 'y')")
		.def("nor", static_cast<Qexpr<Qbit>(Qbit::*)(const Qexpr<Qbit>&) const>(&Qbit::nor), "instantiate Q expression with nor logic, e.g. for Qbit id 'x' and [right] object the expression is !('x' | [right])")

		.def("unlike", static_cast<Qexpr<Qbit>(Qbit::*)(const Qbit&) const>(&Qbit::unlike), "instantiate Q expression with unlike logic, e.g. for Qbit with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def("unlike", static_cast<Qexpr<Qbit>(Qbit::*)(const Qexpr<Qbit>&) const>(&Qbit::unlike), "instantiate Q expression with unlike logic, e.g. for Qbit id 'x' and [right] object the expression is 'x' ^ [right]")
		.def(py::self ^ py::self, "instantiate Q expression with xor logic, e.g. for Qbit with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def(py::self ^ Qexpr<Qbit>(), "instantiate Q expression with xor logic, e.g. for Qbit id 'x' and [right] object the expression is 'x' ^ [right]")

		.def("alike", static_cast<Qexpr<Qbit>(Qbit::*)(const Qbit&) const>(&Qbit::alike), "instantiate Q expression with alike logic, e.g. for Qbit with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("alike", static_cast<Qexpr<Qbit>(Qbit::*)(const Qexpr<Qbit>&) const>(&Qbit::alike), "instantiate Q expression with alike logic, e.g. for Qbit id 'x' and [right] object the expression is !('x' ^ [right])")
		.def("nxor", static_cast<Qexpr<Qbit>(Qbit::*)(const Qbit&) const>(&Qbit::nxor), "instantiate Q expression with nxor logic, e.g. for Qbit with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("nxor", static_cast<Qexpr<Qbit>(Qbit::*)(const Qexpr<Qbit>&) const>(&Qbit::nxor), "instantiate Q expression with nxor logic, e.g. for Qbit id 'x' and [right] object the expression is !('x' ^ [right])")

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qexpr<Qbit>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qexpr<Qbit>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]")

		.def(py::self > py::self, "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' > 'y'")
		.def(py::self > Qexpr<Qbit>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' > [right root]")

		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' >= 'y'")
		.def(py::self >= Qexpr<Qbit>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' >= [right root]")

		.def(py::self < py::self, "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' < 'y'")
		.def(py::self < Qexpr<Qbit>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' < [right root]")

		.def(py::self <= py::self, "instantiate Q comparison expression, e.g. for Qbit with id 'x' and 'y' the expression is 'x' <= 'y'")
		.def(py::self <= Qexpr<Qbit>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' <= [right root]");


	/*=== Qbits ===*/
//	py::class_<Qbits>(m, "Qbits", R"pbdoc(Quantum vector of Q cell references)pbdoc");


/*--- Qbool.h definitions ---*/
	py::class_<Qbool>(m, "Qbool",
		R"pbdoc( Quantum boolean is in superposition state for any value 
				 except 'F' and 'T')pbdoc")
		.def("true", []() { return Qbool::cTrue; })
		.def("false", []() { return Qbool::cFalse; })

		.def(py::init<>())
		.def(py::init<const Qbool&>())
		.def(py::init<const string&>())
		.def(py::init<const string&, Qvalue>())

		.def("id", static_cast<void(Qbool::*)(const string&)>(&Qbool::id), "sets ID")
		.def("id", static_cast<string(Qbool::*)() const>(&Qbool::id), "const get ID")
		.def("noqbs", &Qbool::noqbs, "always returns 1")
		.def("value", static_cast<void(Qbool::*)(Qvalue)>(&Qbool::value), "sets Qvalue")
		.def("value", static_cast<Qvalue(Qbool::*)()>(&Qbool::value), "get Qvalue")
		.def("value", static_cast<Qvalue(Qbool::*)() const>(&Qbool::value), "const get Qvalue")

		.def("toString", &Qbool::toString, "returns string presentation of this Q bit object")
		.def("toString", [](Qbool& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qbool& self) { return self.toString(); })
		.def("__str__", [](Qbool& self) { return self.toString(); })
		.def("__repr__", [](Qbool& self) { return self.toString(); })

		.def("add", &Qbool::add, "adds solutions to this object")
		.def("solution", &Qbool::solution, "returns a solution for this object identified by id")

		/*** Assignments ***/
		.def("_", static_cast<Qassign<Qbool>(Qbool::*)(const Qbool&) const>(&Qbool::operator=), "assigns a value of right Q bit to this Q bit")
		.def("assign", static_cast<Qassign<Qbool>(Qbool::*)(const Qbool&) const>(&Qbool::operator=), "assigns a value of right Q bit to this Q bit")
		.def("_", static_cast<Qassign<Qbool>(Qbool::*)(const Qexpr<Qbool>&) const>(&Qbool::operator=), "assignment of an Q expression creates a Q bit assignment where this Q bit is an assignee")
		.def("assign", static_cast<Qassign<Qbool>(Qbool::*)(const Qexpr<Qbool>&) const>(&Qbool::operator=), "assignment of an Q expression creates a Q bit assignment where this Q bit is an assignee")


		/*** Compound Assignments ***/
		.def(py::self &= py::self, "change value of this object as result of and operation between this and right Q bit")
		.def(py::self &= Qexpr<Qbool>(), "'and assignment' of an Q expression creates a following Q bit assignment [this] = [this] & [right]")

		.def(py::self |= py::self, "change value of this object as result of or operation between this and right Q bit")
		.def(py::self |= Qexpr<Qbool>(), "'or assignment' of an Q expression creates a following Q bit assignment [this] = [this] | [right]")

		.def(py::self ^= py::self, "change value of this object as result of xor operation between this and right Q bit")
		//		.def(py::self ^= Qexpr<Qbool>(), "'xor assignment' of an Q expression creates a following Q bit assignment [this] = [this] ^ [right]")

		/*** Logical ***/
		.def(~py::self, "instantiate Q boolean expression with inversion logic, e.g. for Qbool with id 'x' the expression is '!x' != 'x'")

		.def(py::self & py::self, "instantiate Q expression with and logic, e.g. for Qbool with id 'x' and 'y' the expression is 'x' && 'y'")
		.def(py::self & Qexpr<Qbool>(), "instantiate Q expression with and logic, e.g. for Qbool id 'x' and [right] object the expression is 'x' && [right]")

		.def(py::self | py::self, "instantiate Q expression with or logic, e.g. for Qbool with id 'x' and 'y' the expression is 'x' || 'y'")
		.def(py::self | Qexpr<Qbool>(), "instantiate Q expression with or logic, e.g. for Qbool id 'x' and [right] object the expression is 'x' || [right]")

		.def("unlike", static_cast<Qexpr<Qbool>(Qbool::*)(const Qbool&) const>(&Qbool::unlike), "instantiate Q expression with nand unlikelogic, e.g. for Qbool with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def("unlike", static_cast<Qexpr<Qbool>(Qbool::*)(const Qexpr<Qbool>&) const>(&Qbool::unlike), "instantiate Q expression with unlike logic, e.g. for Qbool id 'x' and [right] object the expression is 'x' ^ [right]")
		.def(py::self ^ py::self, "instantiate Q expression with xor logic, e.g. for Qbool with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def(py::self ^ Qexpr<Qbool>(), "instantiate Q expression with xor logic, e.g. for Qbool id 'x' and [right] object the expression is 'x' ^ [right]")

		.def("alike", static_cast<Qexpr<Qbool>(Qbool::*)(const Qbool&) const>(&Qbool::alike), "instantiate Q expression with alike logic, e.g. for Qbool with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("alike", static_cast<Qexpr<Qbool>(Qbool::*)(const Qexpr<Qbool>&) const>(&Qbool::alike), "instantiate Q expression with alike logic, e.g. for Qbool id 'x' and [right] object the expression is !('x' ^ [right])")
		.def("nxor", static_cast<Qexpr<Qbool>(Qbool::*)(const Qbool&) const>(&Qbool::nxor), "instantiate Q expression with nxor logic, e.g. for Qbool with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("nxor", static_cast<Qexpr<Qbool>(Qbool::*)(const Qexpr<Qbool>&) const>(&Qbool::nxor), "instantiate Q expression with nxor logic, e.g. for Qbool id 'x' and [right] object the expression is !('x' ^ [right])")

		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qbool with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qexpr<Qbool>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qbool with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qexpr<Qbool>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]");


	/*--- Qnary.h definitions ---*/
	py::class_<Bits>(m, "Bits", R"pbdoc(coresponds to a bitset of the same size and unsigned long long (64 bits))pbdoc")
		.def(py::init<>())
		.def(py::init<unsigned long long>())

		.def(py::self == py::self, "compares the contents")

		.def("__setitem__", [](Bits& self, size_t index, bool val) { self[index] = val; }, "Sets a value at the position 'index'")
		.def("__getitem__", [](Bits& self, size_t index) { return bool(self[index]); }, "Returns bit value at 'index' position as a boolean.")
		.def("__len__", [](Bits& self) { return self.size(); }, "Returns size (lenght) of the bitset.")
		.def("test", &Bits::test, "Returns the value of the bit at the position pos (counting from 0). Unlike operator[], performs a bounds check and throws std::out_of_range if pos does not correspond to a valid position in the bitset.")

		.def("all", &Bits::all, "checks if all of the bits are set to true")
		.def("any", &Bits::any, "checks if any of the bits are set to true")
		.def("none", &Bits::none, "checks if none of the bits are set to true")
		.def("count", &Bits::count, "returns the number of bits set to true")

		.def("set", static_cast<Bits & (Bits::*)(size_t, bool)>(&Bits::set), "sets bits to true or given value")
		.def("reset", static_cast<Bits & (Bits::*)(size_t)>(&Bits::reset), "sets bits to false")
		.def("flip", static_cast<Bits & (Bits::*)(size_t)>(&Bits::flip), "toggles the values of bits")

		.def("to_ulong", &Bits::to_ulong, "returns an unsigned long integer representation of the data")
		.def("to_ullong", &Bits::to_ullong, "returns an unsigned long long integer representation of the data")
		.def("to_string", [](Bits& self) { return self.to_string(); })
		.def("__str__", [](Bits& self) { return self.to_string(); })
		.def("__repr__", [](Bits& self) { return self.to_string(); });

	/*--- Qbin.h definitions ---*/
	py::class_<Qbin>(m, "Qbin",
		R"pbdoc( Quantum binary is in unknown state, if any of its quantum 
				 bits is in superposition state)pbdoc")

		.def("Unknown", []() { return Qnary::cUnknown; },
			R"pbdoc(Any binary container or number is unknown, if any of its
					Q bits is in superposition state.)pbdoc")

		.def(py::init<>())
		.def(py::init<const Qbin&>())
		.def(py::init<const string&>())
		.def(py::init<size_t, const string&>())
		.def(py::init<const string&, const Qbits&>())
		.def(py::init<const string&, const Bits&>())
		.def(py::init<const string&, const Bits&, bool>())

		.def("id", static_cast<void(Qbin::*)(const string&)>(&Qbin::id), "sets ID")
		.def("id", static_cast<string(Qbin::*)() const>(&Qbin::id), "const get ID")
		.def("resize", &Qbin::resize)
		.def("resize", [](Qbin& o, size_t size) { return o.resize(size); })
		.def("noqbs", &Qbin::noqbs, "always returns the number of Qbits contained by the object")

		.def("value", static_cast<Bits(Qbin::*)()>(&Qbin::operator Bits), "get Bits value")
		.def("value", static_cast<const Bits(Qbin::*)() const>(&Qbin::operator const Bits), "get Bits value")

		.def("toString", &Qbin::toString, "returns string presentation of this Q bin object")
		.def("toString", [](Qbin& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qbin& self) { return self.toString(); })
		.def("__str__", [](Qbin& self) { return self.toString(); })
		.def("__repr__", [](Qbin& self) { return self.toString(); })

		.def("toQbits", [](Qbin& self) { return self.operator Qbits(); })
		.def("toBits", [](Qbin& self) { return self.operator Bits(); })

		.def("add", &Qbin::add, "adds solutions to this object")
		.def("solution", &Qbin::solution, "returns a solution for this object identified by id")
		.def("reset", &Qbin::reset, "Reset the quantum variable into its initial state without solutions by clearing all solution samples")

		.def("__setitem__", [](Qbin& self, size_t index, Qvalue val) { self[index].value(val); })
		.def("__getitem__", [](Qbin& self, size_t index) { return self[index]; }, "Returns Qbit object at 'index' position.")

		/*** Assignments ***/
		.def("_", static_cast<Qassign<Qbin>(Qbin::*)(const Qbin&) const>(&Qbin::operator=), "assigns a value of right Q creates a Q bin assignment where this Q bin is an assignee")
		.def("assign", static_cast<Qassign<Qbin>(Qbin::*)(const Qbin&) const>(&Qbin::operator=), "assigns a value of right Q creates a Q bin assignment where this Q bin is an assignee")
		.def("_", static_cast<Qassign<Qbin>(Qbin::*)(const Qexpr<Qbin>&) const>(&Qbin::operator=), "assignment of an Q expression creates a Q bin assignment where this Q bin is an assignee")
		.def("assign", static_cast<Qassign<Qbin>(Qbin::*)(const Qexpr<Qbin>&) const>(&Qbin::operator=), "assignment of an Q expression creates a Q bin assignment where this Q bin is an assignee")

		/*** Compound Assignments ***/
		.def(py::self &= py::self, "change value of this object as result of and operation between this and right Q bin")
		.def(py::self &= Qexpr<Qbin>(), "'and assignment' of an Q expression creates a following Q bin assignment [this] = [this] & [right]")

		.def(py::self |= py::self, "change value of this object as result of or operation between this and right Q bin")
		.def(py::self |= Qexpr<Qbin>(), "'or assignment' of an Q expression creates a following Q bin assignment [this] = [this] | [right]")

		.def(py::self ^= py::self, "change value of this object as result of xor operation between this and right Q bin")
		.def(py::self ^= Qexpr<Qbin>(), "'xor assignment' of an Q expression creates a following Q bin assignment [this] = [this] ^ [right]")

		/*** Bitwise ***/
		.def(~py::self, "instantiate Q binary expression with inversion logic, e.g. for Qbin with id 'x' the expression is '~x' != 'x'")

		.def(py::self & py::self, "instantiate Q expression with and logic, e.g. for Qbin with id 'x' and 'y' the expression is 'x' & 'y'")
		.def(py::self & Qexpr<Qbin>(), "instantiate Q expression with and logic, e.g. for Qbin id 'x' and [right] object the expression is 'x' & [right]")

		.def("nand", static_cast<Qexpr<Qbin>(Qbin::*)(const Qbin&) const>(&Qbin::nand), "instantiate Q expression with nand logic, e.g. for Qbin with id 'x' and 'y' the expression is !('x' & 'y')")
		.def("nand", static_cast<Qexpr<Qbin>(Qbin::*)(const Qexpr<Qbin>&) const>(&Qbin::nand), "instantiate Q expression with nand logic, e.g. for Qbin id 'x' and [right] object the expression is !('x' & [right])")

		.def(py::self | py::self, "instantiate Q expression with or logic, e.g. for Qbin with id 'x' and 'y' the expression is 'x' | 'y'")
		.def(py::self | Qexpr<Qbin>(), "instantiate Q expression with or logic, e.g. for Qbin id 'x' and [right] object the expression is 'x' | [right]")

		.def("nor", static_cast<Qexpr<Qbin>(Qbin::*)(const Qbin&) const>(&Qbin::nor), "instantiate Q expression with nor logic, e.g. for Qbin with id 'x' and 'y' the expression is !('x' | 'y')")
		.def("nor", static_cast<Qexpr<Qbin>(Qbin::*)(const Qexpr<Qbin>&) const>(&Qbin::nor), "instantiate Q expression with nor logic, e.g. for Qbin id 'x' and [right] object the expression is !('x' | [right])")


		.def("unlike", static_cast<Qexpr<Qbin>(Qbin::*)(const Qbin&) const>(&Qbin::unlike), "instantiate Q expression with unlike logic, e.g. for Qbin with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def("unlike", static_cast<Qexpr<Qbin>(Qbin::*)(const Qexpr<Qbin>&) const>(&Qbin::unlike), "instantiate Q expression with unlike logic, e.g. for Qbin id 'x' and [right] object the expression is 'x' ^ [right]")
		.def(py::self ^ py::self, "instantiate Q expression with xor logic, e.g. for Qbin with id 'x' and 'y' the expression is 'x' ^ 'y'")
		.def(py::self ^ Qexpr<Qbin>(), "instantiate Q expression with xor logic, e.g. for Qbin id 'x' and [right] object the expression is 'x' ^ [right]")

		.def("alike", static_cast<Qexpr<Qbin>(Qbin::*)(const Qbin&) const>(&Qbin::alike), "instantiate Q expression with alike logic, e.g. for Qbin with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("alike", static_cast<Qexpr<Qbin>(Qbin::*)(const Qexpr<Qbin>&) const>(&Qbin::alike), "instantiate Q expression with alike logic, e.g. for Qbin id 'x' and [right] object the expression is !('x' ^ [right])")
		.def("nxor", static_cast<Qexpr<Qbin>(Qbin::*)(const Qbin&) const>(&Qbin::nxor), "instantiate Q expression with nxor logic, e.g. for Qbin with id 'x' and 'y' the expression is !('x' ^ 'y')")
		.def("nxor", static_cast<Qexpr<Qbin>(Qbin::*)(const Qexpr<Qbin>&) const>(&Qbin::nxor), "instantiate Q expression with nxor logic, e.g. for Qbin id 'x' and [right] object the expression is !('x' ^ [right])")
		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qbool with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qexpr<Qbin>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qbool with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qexpr<Qbin>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]");


	/*--- Qwhole.h definitions ---*/
	py::class_<Qwhole, Qbin>(m, "Qwhole",
		R"pbdoc( Quantum whole is in unknown state, if any of its quantum bits is in superposition state)pbdoc")

		.def("Unknown", []() { return Qwhole::cUnknown; }, R"pbdoc(Qwhole is unknown, if any of its Q bits is in superposition state.)pbdoc")

		.def(py::init<>())
		.def(py::init<const Qwhole&>())
		.def(py::init<const string&>())
		.def(py::init<size_t, const string&>())
		.def(py::init<const string&, const Qbits&>())
		.def(py::init<const string&, unsigned long long>())
		.def(py::init<const string&, const Bits&, bool>())

		.def("value", static_cast<unsigned long long (Qwhole::*)()>(&Qwhole::operator unsigned long long), "get unsigned long long value")
		.def("value", static_cast<const unsigned long long (Qwhole::*)() const>(&Qwhole::operator const unsigned long long), "get const unsigned long long value")

		.def("toString", &Qwhole::toString, "returns string presentation of this Q whole object")
		.def("toString", [](Qwhole& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qwhole& self) { return self.toString(); })
		.def("__str__", [](Qwhole& self) { return self.toString(); })
		.def("__repr__", [](Qwhole& self) { return self.toString(); })

		.def("solution", &Qwhole::solution, "returns a solution for this object identified by id")
		.def("results", &Qwhole::results, "Returns the list of assigned solutions as unsigned long long numbers")
		.def("ulints", &Qwhole::ulints, "Returns the list of assigned solutions as unsigned long integer")


		/*** Assignments ***/
		.def("_", static_cast<Qassign<Qwhole>(Qwhole::*)(const Qwhole&) const>(&Qwhole::operator=), "assigns a value of right Q whole to this Q whole")
		.def("assign", static_cast<Qassign<Qwhole>(Qwhole::*)(const Qwhole&) const>(&Qwhole::operator=), "assigns a value of right Q whole to this Q whole")
		.def("_", static_cast<Qassign<Qwhole>(Qwhole::*)(const Qexpr<Qwhole>&) const>(&Qwhole::operator=), "assignment of an Q expression creates a Q whole assignment where this Q whole is an assignee")
		.def("assign", static_cast<Qassign<Qwhole>(Qwhole::*)(const Qexpr<Qwhole>&) const>(&Qwhole::operator=), "assignment of an Q expression creates a Q whole assignment where this Q whole is an assignee")

		/*** Compound Assignments ***/
		.def(py::self += py::self, "change value of this object as result of add operation between this and right Q whole")
		.def(py::self += Qexpr<Qwhole>(), "'add assignment' of an Q expression creates a following Q whole assignment [this] = [this] + [right]")

		.def(py::self *= py::self, "change value of this object as result of multiply operation between this and right Q whole")
		.def(py::self *= Qexpr<Qwhole>(), "'multiply assignment' of an Q expression creates a following Q whole assignment [this] = [this] * [right]")

		.def(py::self -= py::self, "change value of this object as result of subtract operation between this and right Q whole")
		.def(py::self -= Qexpr<Qwhole>(), "'subtract assignment' of an Q expression creates a following Q whole assignment [this] = [this] - [right]")

		.def(py::self /= py::self, "change value of this object as result of divide operation between this and right Q whole")
		.def(py::self /= Qexpr<Qwhole>(), "'divide assignment' of an Q expression creates a following Q whole assignment [this] = [this] / [right]")

		.def(py::self %= py::self, "change value of this object as result of modulo operation between this and right Q whole")
		.def(py::self %= Qexpr<Qwhole>(), "'modulo assignment' of an Q expression creates a following Q whole assignment [this] = [this] % [right]")


		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' == 'y'")
		.def(py::self == Qexpr<Qwhole>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' != 'y'")
		.def(py::self != Qexpr<Qwhole>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]")

		.def(py::self > py::self, "instantiate Q comparison expression, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' > 'y'")
		.def(py::self > Qexpr<Qwhole>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' > [right root]")

		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' >= 'y'")
		.def(py::self >= Qexpr<Qwhole>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' >= [right root]")

		.def(py::self < py::self, "instantiate Q comparison expression, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' < 'y'")
		.def(py::self < Qexpr<Qwhole>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' < [right root]")

		.def(py::self <= py::self, "instantiate Q comparison expression, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' <= 'y'")
		.def(py::self <= Qexpr<Qwhole>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' <= [right root]")

		/*** Arithmetic ***/

		.def(py::self + py::self, "instantiate Q expression with add logic, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' + 'y'")
		.def(py::self + Qexpr<Qwhole>(), "instantiate Q expression with add logic, e.g. for Qwhole id 'x' and [right] object the expression is 'x' + [right]")

		.def(py::self * py::self, "instantiate Q expression with multiply logic, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' * 'y'")
		.def(py::self * Qexpr<Qwhole>(), "instantiate Q expression with multiply logic, e.g. for Qwhole id 'x' and [right] object the expression is 'x' * [right]")

		.def(py::self - py::self, "instantiate Q expression with subtract logic, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' - 'y'")
		.def(py::self - Qexpr<Qwhole>(), "instantiate Q expression with subtract logic, e.g. for Qwhole id 'x' and [right] object the expression is 'x' - [right]")

		.def(py::self / py::self, "instantiate Q expression with division logic, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' / 'y'")
		.def(py::self / Qexpr<Qwhole>(), "instantiate Q expression with division logic, e.g. for Qwhole id 'x' and [right] object the expression is 'x' / [right]")

		.def(py::self % py::self, "instantiate Q expression with modulo logic, e.g. for Qwhole with id 'x' and 'y' the expression is 'x' % 'y'")
		.def(py::self % Qexpr<Qwhole>(), "instantiate Q expression with modulo logic, e.g. for Qwhole id 'x' and [right] object the expression is 'x' % [right]");


	/*--- Qint.h definitions ---*/
	py::class_<Qint, Qbin>(m, "Qint",
		R"pbdoc( Quantum integer is in unknown state, if any of its quantum bits is in superposition state)pbdoc")

		.def("Unknown", []() { return Qint::cUnknown; }, R"pbdoc(Qint is unknown, if any of its Q bits is in superposition state.)pbdoc")

		.def(py::init<>(), "Default constructor initializes Q integer an empty number")
		.def(py::init<const Qint&>(), "a copy constructor")
		.def(py::init<const string&>(), "Initialize a quantum integer instance with a given id and 0 quantum bits.")
		.def(py::init<size_t, const string&>(), "Initialize quantum integer instance with specified number of quantum bits and a given id, but the unknown value.")
		.def(py::init<const string&, const Qbits&>(), "Initialize Qint isntance with a given id and a given Qbit vector.")
		.def(py::init<const string&, const long long&>(), "Initialize Qint instance with a given id and a deterministic value as a 64 bit integer.")
		.def(py::init<const string&, const long long&, bool>(), "Initialize Qint instance with a given id and a deterministic value as a 64 bit integer, when 3rd .")
		.def(py::init<size_t, const string&, const Bits&>(), "Initialize Q int of given size, with a given id and a deterministic value as a Bits (bitset).")

		.def("value", static_cast<long long (Qbin::*)()>(&Qint::operator long long), "get long long value")
		.def("value", static_cast<const long long (Qbin::*)() const>(&Qint::operator const long long), "get long long value")

		.def("toString", &Qint::toString, "returns string presentation of this Q integer object")
		.def("toString", [](Qint& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qint& self) { return self.toString(); })
		.def("__str__", [](Qint& self) { return self.toString(); })
		.def("__repr__", [](Qint& self) { return self.toString(); })

		.def("solution", &Qint::solution, "returns a solution for this object identified by id")


		/*** Assignments ***/
		.def("_", static_cast<Qassign<Qint>(Qint::*)(const Qint&) const>(&Qint::operator=), "assigns a value of right Q integer to this Q bin")
		.def("assign", static_cast<Qassign<Qint>(Qint::*)(const Qint&) const>(&Qint::operator=), "assigns a value of right Q integer to this Q bin")
		.def("_", static_cast<Qassign<Qint>(Qint::*)(const Qexpr<Qint>&) const>(&Qint::operator=), "assignment of an Q expression creates a Q integer assignment where this Q bin is an assignee")
		.def("assign", static_cast<Qassign<Qint>(Qint::*)(const Qexpr<Qint>&) const>(&Qint::operator=), "assignment of an Q expression creates a Q integer assignment where this Q bin is an assignee")

		/*** Compound Assignments ***/
		.def(py::self += py::self, "change value of this object as result of add operation between this and right Q integer")
		.def(py::self += Qexpr<Qint>(), "'add assignment' of an Q expression creates a following Q integer assignment [this] = [this] + [right]")

		.def(py::self *= py::self, "change value of this object as result of multiply operation between this and right Q integer")
		.def(py::self *= Qexpr<Qint>(), "'multiply assignment' of an Q expression creates a following Q integer assignment [this] = [this] * [right]")

		.def(py::self -= py::self, "change value of this object as result of subtract operation between this and right Q integer")

		.def(py::self /= py::self, "change value of this object as result of divide operation between this and right Q integer")


		/*** Comparison ***/
		.def(py::self == py::self, "instantiate Q comparison expression, e.g. for Qint with id 'x' and 'y' the expression is 'x' == 'y'")
		// REVIEW: enabled; was commented out (< and <= were bound as >=)
		.def(py::self == Qexpr<Qint>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' == [right root]")

		.def(py::self != py::self, "instantiate Q comparison expression, e.g. for Qint with id 'x' and 'y' the expression is 'x' != 'y'")
		// REVIEW: enabled; was commented out (< and <= were bound as >=)
		.def(py::self != Qexpr<Qint>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' != [right root]")

		.def(py::self > py::self, "instantiate Q comparison expression, e.g. for Qint with id 'x' and 'y' the expression is 'x' > 'y'")
		// REVIEW: enabled; was commented out (< and <= were bound as >=)
		.def(py::self > Qexpr<Qint>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' > [right root]")

		.def(py::self >= py::self, "instantiate Q comparison expression, e.g. for Qint with id 'x' and 'y' the expression is 'x' >= 'y'")
		// REVIEW: enabled; was commented out (< and <= were bound as >=)
		.def(py::self >= Qexpr<Qint>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' >= [right root]")

		.def(py::self < py::self, "instantiate Q comparison expression, e.g. for Qint with id 'x' and 'y' the expression is 'x' < 'y'")
		// REVIEW: enabled; was commented out (< and <= were bound as >=)
		.def(py::self < Qexpr<Qint>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' < [right root]")

		.def(py::self <= py::self, "instantiate Q comparison expression, e.g. for Qint with id 'x' and 'y' the expression is 'x' <= 'y'")
		// REVIEW: enabled; was commented out (< and <= were bound as >=)
		.def(py::self <= Qexpr<Qint>(), "instantiate Q comparison expression, e.g. for arguments 'x' and [right] the expression is 'x' <= [right root]")

		/*** Arithmetic ***/
		.def(py::self + py::self, "instantiate Q expression with and logic, e.g. for Qint with id 'x' and 'y' the expression is 'x' + 'y'")
		.def(py::self + Qexpr<Qint>(), "instantiate Q expression with add logic, e.g. for Qint id 'x' and [right] object the expression is 'x' + [right]")

		.def(py::self * py::self, "instantiate Q expression with multiply logic, e.g. for Qint with id 'x' and 'y' the expression is 'x' * 'y'")
		.def(py::self * Qexpr<Qint>(), "instantiate Q expression with multiply logic, e.g. for Qint id 'x' and [right] object the expression is 'x' * [right]")

		// REVIEW_START: subtraction and division of Q integers in Python
		// Qint had no - and / in Python (C++ has them)
		.def(py::self - py::self, "instantiate Q expression with subtract logic, e.g. for Qint with id 'x' and 'y' the expression is 'x' - 'y'")
		.def(py::self - Qexpr<Qint>(), "instantiate Q expression with subtract logic, e.g. for Qint id 'x' and [right] object the expression is 'x' - [right]")
		.def(py::self / py::self, "instantiate Q expression with division logic, e.g. for Qint with id 'x' and 'y' the expression is 'x' / 'y'")
		.def(py::self / Qexpr<Qint>(), "instantiate Q expression with division logic, e.g. for Qint id 'x' and [right] object the expression is 'x' / [right]")
		.def(py::self -= Qexpr<Qint>(), "'subtract assignment' of an Q expression creates a following Q integer assignment [this] = [this] - [right]")
		.def(py::self /= Qexpr<Qint>(), "'divide assignment' of an Q expression creates a following Q integer assignment [this] = [this] / [right]");
		// REVIEW_END


	// REVIEW_START: fixed-point quantum types
	/*--- Qufixed.h, Qfixed.h and Qfixedpoint.h definitions ---*/
	// Qufixed and Qfixed are registered with Qbin as their Python base, not
	// Qwhole and Qint: a function taking a Qwhole (e.g. QwholeExpr.__add__)
	// would otherwise accept a Qufixed and use the integer of its Q bits.
	// Mixed operations with a Qwhole or Qint on the left reach the reflected
	// operators (__radd__, ...) of the fixed-point types.
	py::class_<Qufixed, Qbin> pyQufixed(m, "Qufixed",
		R"pbdoc( Quantum unsigned fixed-point number: a Q whole with an implicit binary
				 point, its value is (the Q whole of its Q bits) / 2^fraction. E.g.
				 Qufixed(2, 3, "x") is unknown, 0.000 to 3.875; Qufixed("a", 2.5) is known,
				 10.1 in binary; Qufixed("b", 2.3) raises an error (2.3 is not exact in
				 binary), Qufixed("b", 2.3, 4) holds the nearest value, 2.3125.)pbdoc");
	pyQufixed
		.def(py::init<>())
		.def(py::init<const Qufixed&>(), "a copy constructor")
		.def(py::init<const string&>(), "an empty Q unsigned fixed-point number with an id")
		.def(py::init<size_t, size_t, const string&>(), "an unknown Q unsigned fixed-point number with 'integer' integer and 'fraction' fraction Q bits")
		.def(py::init<const string&, double>(), "a known Q unsigned fixed-point number with the fewest Q bits; an error if the value is not exact in binary")
		.def(py::init<const string&, double, size_t>(), "a known Q unsigned fixed-point number with 'fraction' fraction Q bits, holding the nearest value")
		.def(py::init<const Qwhole&>(), "a Q whole as a Q unsigned fixed-point number with 0 fraction Q bits")

		.def("fraction", &Qufixed::fraction, "returns the number of fraction Q bits")
		.def("value", [](const Qufixed& self) { return double(self); }, "returns the value, NaN if any Q bit is in superposition")
		.def("toString", &Qufixed::toString, "returns string presentation of this Q unsigned fixed-point number")
		.def("toString", [](Qufixed& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qufixed& self) { return self.toString(); })
		.def("__str__", [](Qufixed& self) { return self.toString(); })
		.def("__repr__", [](Qufixed& self) { return self.toString(); })
		.def("solution", &Qufixed::solution, "returns a string of the solution at evaluation 'atEvltn'")
		.def("solutionReal", &Qufixed::solutionReal, "returns the value of the solution at evaluation 'atEvltn'")
		.def("reals", &Qufixed::reals, "returns the values of all solutions")

		/*** Assignments ***/
		.def("_", [](const Qufixed& self, const Qufixed& right) { return self = right; }, "assigns a value of right Q unsigned fixed-point number to this one")
		.def("assign", [](const Qufixed& self, const Qufixed& right) { return self = right; }, "assigns a value of right Q unsigned fixed-point number to this one")
		.def("_", [](const Qufixed& self, const Qexpr<Qufixed>& right) { return self = right; }, "assigns an expression; an error if it has more fraction Q bits than this")
		.def("assign", [](const Qufixed& self, const Qexpr<Qufixed>& right) { return self = right; }, "assigns an expression; an error if it has more fraction Q bits than this")
		.def("_", [](const Qufixed& self, const Qwhole& right) { return self = right; }, "assigns a Q whole")
		.def("assign", [](const Qufixed& self, const Qwhole& right) { return self = right; }, "assigns a Q whole")
		.def("_", [](const Qufixed& self, const Qexpr<Qwhole>& right) { return self = right; }, "assigns a Q whole expression")
		.def("assign", [](const Qufixed& self, const Qexpr<Qwhole>& right) { return self = right; }, "assigns a Q whole expression");

	py::class_<Qfixed, Qbin> pyQfixed(m, "Qfixed",
		R"pbdoc( Quantum signed fixed-point number: a Q integer (two's complement) with an
				 implicit binary point, its value is (the Q integer of its Q bits) /
				 2^fraction. E.g. Qfixed(2, 2, "x") is unknown, -4.00 to 3.75 (2 integer Q
				 bits, a sign Q bit, 2 fraction Q bits); Qfixed("n", -1.25) is known.)pbdoc");
	pyQfixed
		.def(py::init<>())
		.def(py::init<const Qfixed&>(), "a copy constructor")
		.def(py::init<const string&>(), "an empty Q fixed-point number with an id")
		.def(py::init<size_t, size_t, const string&>(), "an unknown Q fixed-point number with 'integer' integer Q bits, a sign Q bit and 'fraction' fraction Q bits")
		.def(py::init<const string&, double>(), "a known Q fixed-point number with the fewest Q bits; an error if the value is not exact in binary")
		.def(py::init<const string&, double, size_t>(), "a known Q fixed-point number with 'fraction' fraction Q bits, holding the nearest value")
		.def(py::init<const Qint&>(), "a Q integer as a Q fixed-point number with 0 fraction Q bits")

		.def("fraction", &Qfixed::fraction, "returns the number of fraction Q bits")
		.def("value", [](const Qfixed& self) { return double(self); }, "returns the value, NaN if any Q bit is in superposition")
		.def("toString", &Qfixed::toString, "returns string presentation of this Q fixed-point number")
		.def("toString", [](Qfixed& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qfixed& self) { return self.toString(); })
		.def("__str__", [](Qfixed& self) { return self.toString(); })
		.def("__repr__", [](Qfixed& self) { return self.toString(); })
		.def("solution", &Qfixed::solution, "returns a string of the solution at evaluation 'atEvltn'")
		.def("solutionReal", &Qfixed::solutionReal, "returns the value of the solution at evaluation 'atEvltn'")
		.def("reals", &Qfixed::reals, "returns the values of all solutions")

		/*** Assignments ***/
		.def("_", [](const Qfixed& self, const Qfixed& right) { return self = right; }, "assigns a value of right Q fixed-point number to this one")
		.def("assign", [](const Qfixed& self, const Qfixed& right) { return self = right; }, "assigns a value of right Q fixed-point number to this one")
		.def("_", [](const Qfixed& self, const Qexpr<Qfixed>& right) { return self = right; }, "assigns an expression; an error if it has more fraction Q bits than this")
		.def("assign", [](const Qfixed& self, const Qexpr<Qfixed>& right) { return self = right; }, "assigns an expression; an error if it has more fraction Q bits than this")
		.def("_", [](const Qfixed& self, const Qint& right) { return self = right; }, "assigns a Q integer")
		.def("assign", [](const Qfixed& self, const Qint& right) { return self = right; }, "assigns a Q integer")
		.def("_", [](const Qfixed& self, const Qexpr<Qint>& right) { return self = right; }, "assigns a Q integer expression")
		.def("assign", [](const Qfixed& self, const Qexpr<Qint>& right) { return self = right; }, "assigns a Q integer expression")
		.def("_", [](const Qfixed& self, const Qufixed& right) { return self = right; }, "assigns a Q unsigned fixed-point number")
		.def("assign", [](const Qfixed& self, const Qufixed& right) { return self = right; }, "assigns a Q unsigned fixed-point number")
		.def("_", [](const Qfixed& self, const Qwhole& right) { return self = right; }, "assigns a Q whole")
		.def("assign", [](const Qfixed& self, const Qwhole& right) { return self = right; }, "assigns a Q whole");

	py::class_<Qexpr<Qufixed>, Qexpr<Qufixed>::Sp, Qexpression> pyQufixedExpr(m, "QufixedExpr",
		R"pbdoc( Instantiation of a quantum unsigned fixed-point expression)pbdoc");
	pyQufixedExpr
		.def(py::init<>())
		.def(py::init<const Qop::Sp&>())
		.def(py::init<const Qexpr<Qufixed>&>());

	py::class_<Qexpr<Qfixed>, Qexpr<Qfixed>::Sp, Qexpression> pyQfixedExpr(m, "QfixedExpr",
		R"pbdoc( Instantiation of a quantum fixed-point expression)pbdoc");
	pyQfixedExpr
		.def(py::init<>())
		.def(py::init<const Qop::Sp&>())
		.def(py::init<const Qexpr<Qfixed>&>());

	py::class_<Qassign<Qufixed>, Qassign<Qufixed>::Sp, Qassignment>(m, "QufixedAssign",
		R"pbdoc( Instantiation of a quantum unsigned fixed-point assignment)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qufixed&>())
		.def(py::init<const Qufixed&, const Qexpr<Qufixed>&>())
		.def(py::init<const Qassign<Qufixed>&>())
		.def("assignee", [](Qassign<Qufixed>& self) { return *dynamic_pointer_cast<Qufixed>(self.assignee()); }, "returns a reference to the Qufixed assignee");

	py::class_<Qassign<Qfixed>, Qassign<Qfixed>::Sp, Qassignment>(m, "QfixedAssign",
		R"pbdoc( Instantiation of a quantum fixed-point assignment)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qfixed&>())
		.def(py::init<const Qfixed&, const Qexpr<Qfixed>&>())
		.def(py::init<const Qassign<Qfixed>&>())
		.def("assignee", [](Qassign<Qfixed>& self) { return *dynamic_pointer_cast<Qfixed>(self.assignee()); }, "returns a reference to the Qfixed assignee");

	// The operators of each fixed-point type and expression with every number
	// type on the right; the C++ operators align the binary points
	BindFixedOperators<Qufixed>(pyQufixed);
	BindFixedOperators<Qexpr<Qufixed>>(pyQufixedExpr);
	BindFixedOperators<Qfixed>(pyQfixed);
	BindFixedOperators<Qexpr<Qfixed>>(pyQfixedExpr);

	// Truncation and rounding, chosen in the statement (Voya, 28 Dec 07:53)
	BindTruncation<Qufixed>(m);
	BindTruncation<Qexpr<Qufixed>>(m);
	BindTruncation<Qfixed>(m);
	BindTruncation<Qexpr<Qfixed>>(m);

	py::class_<Narrowing<Qufixed>> pyQufixedNarrowing(m, "QufixedNarrowing",
		R"pbdoc( r.truncating() or r.rounding() of a Qufixed r: r.truncating()._(x * y)
				 assigns x * y truncated to r's fraction Q bits)pbdoc");
	BindNarrowing<Qufixed, Qufixed>(pyQufixedNarrowing);
	BindNarrowing<Qufixed, Qexpr<Qufixed>>(pyQufixedNarrowing);
	BindNarrowing<Qufixed, Qwhole>(pyQufixedNarrowing);
	BindNarrowing<Qufixed, Qexpr<Qwhole>>(pyQufixedNarrowing);

	py::class_<Narrowing<Qfixed>> pyQfixedNarrowing(m, "QfixedNarrowing",
		R"pbdoc( r.truncating() or r.rounding() of a Qfixed r: r.rounding()._(s * t)
				 assigns s * t rounded to r's fraction Q bits)pbdoc");
	BindNarrowing<Qfixed, Qfixed>(pyQfixedNarrowing);
	BindNarrowing<Qfixed, Qexpr<Qfixed>>(pyQfixedNarrowing);
	BindNarrowing<Qfixed, Qufixed>(pyQfixedNarrowing);
	BindNarrowing<Qfixed, Qexpr<Qufixed>>(pyQfixedNarrowing);
	BindNarrowing<Qfixed, Qint>(pyQfixedNarrowing);
	BindNarrowing<Qfixed, Qexpr<Qint>>(pyQfixedNarrowing);
	BindNarrowing<Qfixed, Qwhole>(pyQfixedNarrowing);
	BindNarrowing<Qfixed, Qexpr<Qwhole>>(pyQfixedNarrowing);

	pyQufixed
		.def("truncating", &Qufixed::truncating, "r.truncating()._(value) assigns the value truncated to r's fraction Q bits")
		.def("rounding", &Qufixed::rounding, "r.rounding()._(value) assigns the value rounded (half up) to r's fraction Q bits");
	pyQfixed
		.def("truncating", &Qfixed::truncating, "r.truncating()._(value) assigns the value truncated to r's fraction Q bits")
		.def("rounding", &Qfixed::rounding, "r.rounding()._(value) assigns the value rounded (half up) to r's fraction Q bits");

	// Compound assignments, e.g. x += y is x = x + y
	BindFixedCompound<Qufixed, Qufixed>(pyQufixed);
	BindFixedCompound<Qufixed, Qexpr<Qufixed>>(pyQufixed);
	BindFixedCompound<Qufixed, Qwhole>(pyQufixed);
	BindFixedCompound<Qufixed, Qexpr<Qwhole>>(pyQufixed);
	BindFixedCompound<Qfixed, Qfixed>(pyQfixed);
	BindFixedCompound<Qfixed, Qexpr<Qfixed>>(pyQfixed);
	BindFixedCompound<Qfixed, Qufixed>(pyQfixed);
	BindFixedCompound<Qfixed, Qexpr<Qufixed>>(pyQfixed);
	BindFixedCompound<Qfixed, Qint>(pyQfixed);
	BindFixedCompound<Qfixed, Qexpr<Qint>>(pyQfixed);
	BindFixedCompound<Qfixed, Qwhole>(pyQfixed);
	BindFixedCompound<Qfixed, Qexpr<Qwhole>>(pyQfixed);
	// REVIEW_END

	/*--- Qroutine.h definitions---*/
	py::class_<Qroutine, Qroutine::Sp, Qstatement>(m, "Qroutine",
		R"pbdoc( Quantum routine is a quantum definition with a sequence of 
				 logical quantum statements organized as quantum block)pbdoc")

		.def(py::init<>(), "default constructor")
		.def(py::init<const Qroutine&>(), "copy constructor")
		.def(py::init<const string&>(),
			"creates quantum routine with a name")
		.def(py::init<const string&, const Qbinder&>(),
			"creates a named quantum routine with a given arguments in a quantum binder")
		.def(py::init<const string&, const Qblock&>(),
			"creates a named quantum routine with a given logic as a quantum block")
		.def(py::init<const string&, const Qbinder&, const Qblock&>(),
			R"pbdoc( creates a named quantum routine with a given arguments in a quantum
					 binder and a given logic as a quantum block)pbdoc")

		.def("noqbs", &Qroutine::noqbs, 
			"Returns the number of Q bits that the Q routine holds")

		.def("compile", &Qroutine::compile,
			"Compiles this quantum block to generate quantum solver code")

		.def("toString", &Qroutine::toString, 
			"returns string presentation of this Q routine object")
		.def("toString", [](Qroutine& self, bool decomposed) 
										{ return self.toString(decomposed); })
		.def("toString", [](Qroutine& self) { return self.toString(); })
		.def("__str__", [](Qroutine& self) { return self.toString(); })
		.def("__repr__", [](Qroutine& self) { return self.toString(); })

		.def("add", &Qroutine::add, 
			"Add a quantum evaluation to this Q routine.")
		.def("solution", &Qroutine::solution, 
			R"pbdoc( For added sample set(s), returns a string represnting 'at'
				solution of operands of statements within this Q routine)pbdoc")
		.def("solve", &Qroutine::solve,
			"Solve this Q routine and return a string with all solutions")
		.def("compute", &Qroutine::compute, 
			"Returns computed sample set with all solutions for the Q routine logic")
		.def("reset", &Qroutine::reset, "Clear all solution samples")

		.def(py::self << Qexpr<Qbit>())
		.def(py::self << Qexpr<Qbool>())
		.def(py::self << Qexpr<Qbin>())
		.def(py::self << Qexpr<Qwhole>())
		.def("_", [](Qroutine& self, const Qexpr<Qwhole>& right) 
			{ self << right; return self; })
		// REVIEW_START: Q integers in blocks, routines and functions
		.def(py::self << Qexpr<Qint>())
		.def("_", [](Qroutine& self, const Qexpr<Qint>& right)
			{ self << right; return self; })
		// REVIEW_END
		// REVIEW_START: fixed-point quantum types
		.def(py::self << Qexpr<Qufixed>())
		.def("_", [](Qroutine& self, const Qexpr<Qufixed>& right)
			{ self << right; return self; })
		.def(py::self << Qexpr<Qfixed>())
		.def("_", [](Qroutine& self, const Qexpr<Qfixed>& right)
			{ self << right; return self; })
		// REVIEW_END

		.def(py::self << Qassign<Qbit>())
		.def(py::self << Qassign<Qbool>())
		.def(py::self << Qassign<Qbin>())
		.def(py::self << Qassign<Qwhole>())
		.def("_", [](Qroutine& self, const Qassign<Qwhole>& right) 
			{ self << right; return self; })
		// REVIEW_START: Q integers in blocks, routines and functions
		.def(py::self << Qassign<Qint>())
		.def("_", [](Qroutine& self, const Qassign<Qint>& right)
			{ self << right; return self; })
		// REVIEW_END
		// REVIEW_START: fixed-point quantum types
		.def(py::self << Qassign<Qufixed>())
		.def("_", [](Qroutine& self, const Qassign<Qufixed>& right)
			{ self << right; return self; })
		.def(py::self << Qassign<Qfixed>())
		.def("_", [](Qroutine& self, const Qassign<Qfixed>& right)
			{ self << right; return self; })
		// REVIEW_END

		.def(py::self << Qblock())
		.def(py::self << Qroutine())
		;


	/*--- Qbinder.h definitions---*/
	py::class_<Qbinder>(m, "Qbinder",
		R"pbdoc(A Q binder is a collection quantum operands, used to be report
					together on thier added solutions.)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qbinder&>())
		.def(py::init<const Qevaluations&>())

		.def("noqbs", &Qbinder::noqbs, "Returns the number of Q bits that the Q binder holds")

		.def("toString", &Qbinder::toString, "returns string presentation of this Q binder object")
		.def("toString", [](Qbinder& self, bool decomposed) { return self.toString(decomposed); })
		.def("toString", [](Qbinder& self) { return self.toString(); })
		.def("__str__", [](Qbinder& self) { return self.toString(); })
		.def("__repr__", [](Qroutine& self) { return self.toString(); })

		.def("add", &Qbinder::add, "Add a quantum evaluation to this Q binder the combination of node values should be different for each sample")
		.def("solution", &Qbinder::solution, "For added sample set(s), returns a string represnting 'at' solution of operands of statements within this Q binder")
		.def("solutions", &Qbinder::solutions, "For added sample set(s), returns a string represnting all solutions of operands contained in the Q binder")
		.def("reset", &Qbinder::reset, "Clear all solution samples")

		.def(py::self << Qbit())
		.def(py::self << Qbool())
		.def(py::self << Qbin())
		.def(py::self << Qwhole())
		.def(py::self << Qint()) // REVIEW: Q integers in a binder
		// REVIEW_START: fixed-point quantum types
		.def(py::self << Qufixed())
		.def(py::self << Qfixed())
		// REVIEW_END

		//		.def("__getitem__", [](Qbinder& self, size_t at) { return self[at].get(); })
		//		.def("__getitem__", [](Qbinder& self, string id) { return self[id].get(); });
		.def("__getitem__", [](Qbinder& self, size_t at) { return &(*self[at]); })
		.def("__getitem__", [](Qbinder& self, string id) { return &(*self[id]); });


	/*--- Qevaluation.h definitions ---*/
	py::class_<Qevaluation>(m, "Qevaluation",
		R"pbdoc(A quantum sample is defined as a dictionary (map) of definition nodes and their values. The node names are defined by coresponding compiled quantum statement object sent to a quantum solver)pbdoc")
		.def(py::init<>())
		.def(py::init<const Qevaluation&>())
		.def(py::init<const Qsample&, double>())
		.def(py::init<double, const Qsample&>())

		.def("reset", &Qevaluation::reset, "Reset this evaluation to initial values")
		.def("isValid", &Qevaluation::isValid, "The evaluation is valid if the sample set has elements")

		.def(py::self += py::self, "Merge this and right evaluation with same or different elements")
		.def(py::self + py::self, "Return a quantum evaluation with merge elements from this and right object")

		.def("sample", [](const Qevaluation& o) { return o.sample(); })
		.def("energy", [](const Qevaluation& o) { return o.energy(); })
		.def("__str__", [](Qevaluation& self) { return self.toString(); })
		.def("__repr__", [](Qevaluation& self) { return self.toString(); });

	m.def("Qevaluations", []() { return Qevaluations(); },
		R"pbdoc( A list of quantum evaluations, e.g. a quantum solver would return for a compiled quantum statement.)pbdoc");

	/*--- Qsolver.h definitions ---*/
	py::class_<Qsolver, Qsolver::Sp>(m, "Qsolver",
		R"pbdoc(Quantum solver abstraction evaluates solutions for a compiled quantum statement.)pbdoc")
		.def_static("Active", static_cast<void (*)(Qsolver::Sp)>(&Qsolver::Active),
			"Sets an active quantum solver to be used as a default solver")
		.def_static("Active", static_cast<Qsolver::Sp(*)()>(&Qsolver::Active),
			"Returns an active quantum solver used as a default solver")
		// REVIEW_START: no solver registered
		// The registry these reach is this module's own. Each of d5, d5o
		// and d5q carries its own copy of the dann5 core, so a solver
		// registered inside d5o is not in the registry that a statement's
		// solve() reads, which is d5's: a statement's classes are bound
		// here, so this module's code runs them. dann5/__init__.py
		// registers the solvers of d5o and d5q here, through Register
		// below, which is why 'import dann5' and not 'import d5' is the
		// supported way in.
		.def_static("Register", [](const string& name, py::function creator) {
				Qsolver::Register(name, [creator]() {
					py::gil_scoped_acquire gil;
					return creator().cast<Qsolver::Sp>();
				});
			}, py::arg("name"), py::arg("creator"),
			R"pbdoc(Registers a solver under a name, e.g. "exhaustive" or "elim". The
					creator is called with no arguments and returns a solver. A name
					registered again replaces the creator registered before it.)pbdoc")
		.def_static("Create", &Qsolver::Create, py::arg("name"),
			"Returns a new solver registered under the name, or None")
		.def_static("Names", &Qsolver::Names,
			"Returns the names of the registered solvers")
		.def_static("Active", static_cast<bool(*)(const string&)>(&Qsolver::Active),
			py::arg("name"),
			R"pbdoc(Makes a new solver of the registered name the active one; returns
					False, and keeps the active solver, if the name is unknown.)pbdoc")
		.def_static("Default", static_cast<string(*)()>(&Qsolver::Default),
			R"pbdoc(The name of the solver that solve() uses when no solver was made
					active: the name set by Default(name), else the DANN5_SOLVER
					environment variable, else "exhaustive".)pbdoc")
		.def_static("Default", static_cast<void(*)(const string&)>(&Qsolver::Default),
			py::arg("name"), "Sets the name of the default solver")
		// REVIEW_END
//		.def(py::init<>())
		.def("solution", &Qsolver::solution,
			"Override to return quantum evaluations for a compiled quantum statement")
		// REVIEW_START: paging, step 3
		.def("capacity", &Qsolver::capacity,
			R"pbdoc(Returns the biggest problem, in QUBO nodes or circuit
					 qubits, that this solver should be given. A page solver
					 asks its page solver for it, so that a page always fits
					 the solver it is sent to.)pbdoc")

		.def("fits", &Qsolver::fits,
			R"pbdoc(Returns True when this solver can solve a problem of the
					 given number of nodes, which by default is a problem
					 within its capacity. Override it in Python for a solver
					 whose limit is not a size, e.g. a quantum processor that
					 can only tell by embedding the QUBO into its topology.)pbdoc")

		.def("report", &Qsolver::report,
			R"pbdoc(Returns what this solver has to report about its last
					 solution(), e.g. the elimination width, the runs that
					 passed, or the lowest energy.)pbdoc")
		// REVIEW_END

		.def("valid", &Qsolver::valid,
			R"pbdoc(Returns False when the last solution found no assignment
					 that satisfies the statement.)pbdoc");

	// REVIEW_START: paging, steps 2 and 3
	/*--- Qjoin.h definitions ---*/
	py::class_<Qjoin>(m, "Qjoin",
		R"pbdoc( Joins the evaluations of the pages of a paged statement into
				 the evaluations of the whole statement. Two evaluations join
				 when they give the same value to every node their pages
				 share, and the joined energy is the sum of their energies.)pbdoc")

		.def(py::init<size_t, double>(),
			py::arg("limit") = Qjoin::cNoLimit, py::arg("tolerance") = 0)

		.def("add", &Qjoin::add,
			"Joins the evaluations of a page with the evaluations joined so far")
		.def("evaluations", &Qjoin::evaluations,
			"Returns the joined evaluations")
		.def("compromise", &Qjoin::compromise,
			R"pbdoc(Returns the last join that wasn't empty: the solutions of
					 the whole statement, or the best the pages could do when
					 there is no solution.)pbdoc")
		.def("solved", &Qjoin::solved,
			"Returns True when the pages added still have solutions in common")
		.def("pages", &Qjoin::pages, "Returns the number of pages added")
		.def("emptyAt", &Qjoin::emptyAt,
			"Returns the ordinal of the page that left the join empty, or 0")
		.def("peak", &Qjoin::peak,
			"Returns the evaluations of the biggest join, i.e. what joining the pages in this order costs")
		.def("overflowed", &Qjoin::overflowed,
			"Returns True when a join was bigger than the limit, so a solution can be missing")
		.def("energy", &Qjoin::energy,
			"Returns the lowest energy of the joined evaluations")
		.def("limit", static_cast<size_t (Qjoin::*)() const>(&Qjoin::limit),
			"Returns the number of evaluations a join keeps")
		.def("limit", static_cast<void (Qjoin::*)(size_t)>(&Qjoin::limit),
			"Sets the number of evaluations a join keeps; Qjoin.cNoLimit for all")
		.def("tolerance",
			static_cast<double (Qjoin::*)() const>(&Qjoin::tolerance),
			"Returns the energy window above the lowest energy that a join keeps")
		.def("tolerance",
			static_cast<void (Qjoin::*)(double)>(&Qjoin::tolerance),
			R"pbdoc(Sets the energy window above the lowest energy that a join
					 keeps. A page solved by a quantum processor returns more
					 than its lowest energy, so it needs a window.)pbdoc")
		.def("reset", &Qjoin::reset, "Resets the join, keeping its settings")
		.def_static("order", &Qjoin::order,
			R"pbdoc(Returns the order in which the pages with the given nodes
					 should be joined, so that the joins stay as small as they
					 can.)pbdoc")
		.def_readonly_static("cNoLimit", &Qjoin::cNoLimit);

	/*--- PageSolver.h definitions ---*/
	py::class_<Qpage>(m, "Qpage",
		R"pbdoc( What solving one page of a paged statement cost and returned.)pbdoc")
		.def_readonly("nodesNo", &Qpage::nodesNo, "the page's nodes, or qubits")
		.def_readonly("branchesNo", &Qpage::branchesNo, "the page's branches, or gates")
		.def_readonly("evaluationsNo", &Qpage::evaluationsNo, "the evaluations the page solver returned")
		.def_readonly("energy", &Qpage::energy, "the lowest energy of the page")
		.def_readonly("milliseconds", &Qpage::milliseconds, "the time the page took")
		.def_readonly("report", &Qpage::report, "what the page solver reported");

	py::class_<PageSolver, PageSolver::Sp, Qsolver>(m, "PageSolver",
		R"pbdoc( Solves a quantum statement that doesn't fit a solver by
				 splitting it into pages and joining the solutions of the
				 pages. A derived class says what a page is: QuboPageSolver
				 in the dann5.d5o module pages a statement into sub-QUBOs.)pbdoc")

		.def("solution", static_cast<Qevaluations (PageSolver::*)
								(const Qstatement&)>(&PageSolver::solution),
			"Returns the solutions of a quantum statement, solved page by page")
		.def("valid", &PageSolver::valid,
			"Returns False when the pages have no solution in common")
		.def("capacity", &PageSolver::capacity,
			"A page solver takes a statement of any size: that is what it is for")
		.def("pageCapacity", &PageSolver::pageCapacity,
			"Returns the biggest page this solver gives to the solver of its pages")
		.def("report", &PageSolver::report, "Reports the pages and their join")
		// REVIEW_START: durations out of the report
		.def("timing", &PageSolver::timing,
			"Returns what the pages and the join took, as text for a human")
		// REVIEW_END
		.def("pages", &PageSolver::pages, "Returns what each page cost and returned")
		.def("join", static_cast<const Qjoin& (PageSolver::*)() const>
												(&PageSolver::join),
			py::return_value_policy::reference_internal,
			"Returns the join of the pages' solutions")
		.def("repagings", &PageSolver::repagings,
			"Returns the times the statement was paged again, into smaller pages")
		.def("pagesTime", &PageSolver::pagesTime, "the time the pages took, in milliseconds")
		.def("joinTime", &PageSolver::joinTime, "the time the join took, in milliseconds")
		.def("time", &PageSolver::time, "the time the pages and the join took")
		.def("reset", &PageSolver::reset, "Clears the last solution");
	// REVIEW_END

	/*--- Qcompiler.h definitions ---*/
	py::class_<Qcompiler>(m, "Qcompiler",
		R"pbdoc( An abstration of quantum operation compiler is an integration
				 point for conversion of dann5 quantum peration to target
				 quantum solver presentation, like qiskit in case of IBM or Qubo
				 in case of D-Wave)pbdoc")
//		.def(py::init<>())
		.def("compile", &Qcompiler::compile, "A method to be executed by active Qsolver when solving a quantum statement.");

	/*--- DwaveSolver.h definitions ---*/
	py::class_<Qfunction, Qfunction::Sp, PyQfunction>(m, "Qfunction",
		R"pbdoc( A generic quantum function definition.)pbdoc")
		.def(py::init<const PyQfunction&>(), R"pbdoc( Copy constructor.)pbdoc")
		.def(py::init<const string&>(), R"pbdoc( Construct quantum function instance with name as 
			its identity and the default number of arguments is 0.)pbdoc")
		.def(py::init<const string&, size_t>(), R"pbdoc( Construct quantum function instance with name as 
			its identity and  number of arguments.)pbdoc")
		.def(py::init<const string&, const Qblock&>(), R"pbdoc( Construct quantum function instance with name as its identity with a
			logic defined by the block and the default number of arguments is 0.)pbdoc")
		.def(py::init<const string&, const Qblock&, size_t>(), R"pbdoc(  Construct quantum function instance with name as its identity with a
			logic defined by the block and  number of arguments.)pbdoc")
		.def(py::init<const string&, const Qstatements&>(), R"pbdoc( Construct quantum function instance with name as its identity with a
			logic defined by the list of quantum statetments and the default number of arguments is 0.)pbdoc")
		.def(py::init<const string&, const Qstatements&, size_t>(), R"pbdoc(  Construct quantum function instance with name as its identity with a
			logic defined by the list of quantum statetments and  number of arguments.)pbdoc")

		.def("clone", &Qfunction::clone,
			R"pbdoc(Override to return a copy of this object)pbdoc")
		.def("refresh", &Qfunction::refresh,
			R"pbdoc(Override to define logic and to add assigned output and inputs into quantum function's binder)pbdoc")
		.def("operands", &Qfunction::operands,
			R"pbdoc(Set quantum operation output and the list of inputs and calls refresh() method
					 throws invalid_argument exception when # of inputs in the list is not
					 the same as value defined by noInputs() const)pbdoc")

		.def("__str__", [](Qblock& o) { return o.toString(); })
		.def("__repr__", [](Qblock& o) { return o.toString(); })

		.def(py::self << Qexpr<Qbit>())
		.def(py::self << Qexpr<Qbool>())
		.def(py::self << Qexpr<Qbin>())
		.def(py::self << Qexpr<Qwhole>())
		.def("_", [](Qroutine& self, const Qexpr<Qwhole>& right)
			{ self << right; return self; })
		// REVIEW_START: Q integers in blocks, routines and functions
		.def(py::self << Qexpr<Qint>())
		.def("_", [](Qroutine& self, const Qexpr<Qint>& right)
			{ self << right; return self; })
		// REVIEW_END
		// REVIEW_START: fixed-point quantum types
		.def(py::self << Qexpr<Qufixed>())
		.def("_", [](Qroutine& self, const Qexpr<Qufixed>& right)
			{ self << right; return self; })
		.def(py::self << Qexpr<Qfixed>())
		.def("_", [](Qroutine& self, const Qexpr<Qfixed>& right)
			{ self << right; return self; })
		// REVIEW_END

		.def(py::self << Qassign<Qbit>())
		.def(py::self << Qassign<Qbool>())
		.def(py::self << Qassign<Qbin>())
		.def(py::self << Qassign<Qwhole>())
		.def("_", [](Qroutine& self, const Qassign<Qwhole>& right)
			{ self << right; return self; })
		// REVIEW_START: Q integers in blocks, routines and functions
		.def(py::self << Qassign<Qint>())
		.def("_", [](Qroutine& self, const Qassign<Qint>& right)
			{ self << right; return self; })
		// REVIEW_END
		// REVIEW_START: fixed-point quantum types
		.def(py::self << Qassign<Qufixed>())
		.def("_", [](Qroutine& self, const Qassign<Qufixed>& right)
			{ self << right; return self; })
		.def(py::self << Qassign<Qfixed>())
		.def("_", [](Qroutine& self, const Qassign<Qfixed>& right)
			{ self << right; return self; })
		// REVIEW_END

		.def(py::self << Qblock())
		.def(py::self << Qroutine());
}
