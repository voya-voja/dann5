#include <Circuits.h>
#include <QcellOps.h>

using namespace dann5;
using namespace dann5::qiskit;

/**** Instruction ****/
void Instruction::append(const Qubits& qbts, const Clbits& clbts)
{
    mQubits.insert(mQubits.end(), qbts.begin(), qbts.end());
    mClbits.insert(mClbits.end(), clbts.begin(), clbts.end());
}

Instruction::operator string() const
{
    string str("CircuitInstruction(operation=Instruction(name='");
    str += name() + "', num_qubits=";
    str += to_string(num_qubits()) + ", num_clbits=";
    str += to_string(num_clbits()) + ", params=[]), qubits=(";
    for (auto qbt : mQubits)
        str += QuantumBit(qbt);
    str += "), clbits=(";
    for (auto clbt : mClbits)
        str += ClassicalBit(clbt);
    str += "))";
    return str;
}

ostream& dann5::qiskit::operator<< (ostream& out, const Instruction& right) 
{
    out << string(right);
    return out;
}

/**** Instructions ****/
Instructions& dann5::qiskit::operator+=(Instructions& left, const Instructions& right)
{
    left.insert(left.end(), right.begin(), right.end());
    return left;
}

Instructions dann5::qiskit::operator+(const Instructions& left, const Instructions& right)
{
    Instructions result(left);
    result += right;
    return result;
}

std::ostream& dann5::qiskit::operator<< (std::ostream& out, const Instructions& right)
{
    for (auto instruction : right)
        out << instruction << endl;
    return out;
}
/**** QuOperandsMap ****/
QuOperandsMap& dann5::qiskit::operator+=(QuOperandsMap& left, const QuOperandsMap& right)
{
    left.insert(right.begin(), right.end());
    return left;
}

QuOperandsMap dann5::qiskit::operator+(const QuOperandsMap& left, const QuOperandsMap& right)
{
    QuOperandsMap result(left);
    result += right;
    return result;
}

/**** Circuit ****/
size_t Circuit::nodesNo() const
{
    size_t noNodes = 0;
    for (auto oprndMapElmnt : mOperands)
    {
        // oprndMapElmnt.operand.qubit.qureg
        QuReg oprndReg(oprndMapElmnt.second.first.first);
        noNodes += oprndReg.mNumQubits;
    }
    return noNodes;
}

string Circuit::draw() const
{
    vector<string> lines;
    size_t qbNameSize = 10;
    // draw qu(antum)-bits
    for (auto operand : mOperands)
    {
        QuantumBit qubit(operand.second.first);
        string line(qubit.mRegister.mName);
        line.insert(0, qbNameSize - line.size(), ' ');
        line += ": ";
        lines.push_back(line);
    }
    const Instructions& instrctns = Circuit::instructions();
    bool measuresMode = false;
    for (auto instruction : instrctns)
    {
        string instrctn = instruction.name();
        Qubits qubits = instruction.qubits();
        size_t lineCount = 0;
        for (auto operand : mOperands)
        {
            bool emptyLine = true;
            QuantumBit oprndQubit(operand.second.first);
            size_t atQubit = 0, lastQubit = qubits.size() - 1;
            for (auto qubit : qubits)
            {
                emptyLine = QuantumBit(qubit).mRegister.mName != oprndQubit.mRegister.mName;
                if (!emptyLine)
                {
                    if (lastQubit == atQubit)
                    {
                        if (instrctn == "measure")
                        {
                            ClassicalBit clbit(instruction.clbits()[0]);
                            lines[lineCount] += " " + to_string(clbit.mAt) + " ";
                            measuresMode = true;
                        }
                        else if (lastQubit == 0)
                        {
                            if (instrctn == "reset")
                                lines[lineCount] += "|0>";
                            else
                                lines[lineCount] += "-" + instrctn + "-";
                        }
                        else
                            lines[lineCount] += "-X-";
                    }
                    else if(instrctn == "swap")
                        lines[lineCount] += "-X-";
                    else
                        lines[lineCount] += "-+-";
                    break;
                }
                atQubit++;
            }
            if (emptyLine && !measuresMode)
                lines[lineCount] += "---";
            lineCount += 1;
        }
    }
    string drawing("");
    for (auto line : lines)
        drawing += line + "\n";
    return drawing;
}

std::ostream& dann5::qiskit::operator << (std::ostream& out, const Circuit& circuit)
{
    out << circuit.draw();
    return out;
}

/**** Circuits ****/
Circuits& dann5::qiskit::operator+=(Circuits& left, const Circuits& right)
{
    left.insert(left.end(), right.begin(), right.end());
    return left;
}

Circuits dann5::qiskit::operator+(const Circuits& left, const Circuits& right)
{
    Circuits result(left);
    result += right;
    return result;
}

std::ostream& dann5::qiskit::operator<< (std::ostream& out, const Circuits& right)
{
    for (auto circuit : right)
        out << circuit;
    return out;
}

/**** Measure Circuit ****/
Instruction MeasureCircuit::Measure(const Qubit& arg, const Clbit& cl)
{
    return Instruction("measure", { arg }, { cl });
}

MeasureCircuit::MeasureCircuit()
:mClbit(ClassicalBit(ClReg(1, "cl"), 0))
{}

MeasureCircuit::MeasureCircuit(const ClassicalBit& clbit)
    :mClbit(clbit)
{}

Instructions MeasureCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 1)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the
        // text instead of appending the number (-Wstring-plus-int).
        //throw logic_error(
        //    "Error @MeasureCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @MeasureCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    return { Measure(arguments[0], mClbit) };
}

string MeasureCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string drawing = "\t  a_0: -M-";
    return drawing;
}

/**** Hadamard Circuit ****/
Instruction HadamardCircuit::Hadamard(const Qubit& arg)
{
    return Instruction("h", { arg });
}

HadamardCircuit::HadamardCircuit()
{
}

Instructions HadamardCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 1)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //        "Error @HadamardCircuit::instructions: arguments size is "
        //        + arguments.size());
        throw logic_error(
                "Error @HadamardCircuit::instructions: arguments size is "
                + to_string(arguments.size()));
        // REVIEW_END
    return { Hadamard(arguments[0]) };
}

string HadamardCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string drawing = "\t  a_0: -h-";
    return drawing;
}

/**** Reset Circuit ****/
Instruction ResetCircuit::Reset(const Qubit& arg)
{
    return Instruction("reset", { arg });
}

ResetCircuit::ResetCircuit()
{
}

Instructions ResetCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 1)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @ResetCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @ResetCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    return { Reset(arguments[0]) };
}

string ResetCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string drawing = "\t  a_0: |0>";
    return drawing;
}

/**** Invert Circuit ****/
Instruction InvertCircuit::Not(const Qubit& arg)
{
    return Instruction("x", { arg });
}

InvertCircuit::InvertCircuit()
{
}

Instructions InvertCircuit::create(const Qubits& arguments) const
{
    // REVIEW_START: invert into an output
    // The compiler passes the input and the output of o = ~i: o gets the
    // inverted input, and i is unchanged
    if (arguments.size() == 2)
        return { OperatorCircuit::ControlledNot(arguments[0], arguments[1]),
                 Not(arguments[1]) };
    // REVIEW_END
    if (arguments.size() != 1)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @InvertCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @InvertCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    return { Not(arguments[0]) };
}

string InvertCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string drawing = "\t  a_0: -x-";
    return drawing;
}

/**** Operator Circuit ****/
Instruction OperatorCircuit::ControlledNot(const Qubit& in, const Qubit& out)
{
    // i_0: -+-
    // o_0: -X-
    return Instruction("cx", { in, out });
}

Instruction OperatorCircuit::Swap(const Qubit& in, const Qubit& out)
{
    // i_0: -X-
    // o_0: -X-
    return Instruction("swap", { in, out });
}

// REVIEW_START: comparisons with check bits
Instructions OperatorCircuit::Check(const string& mark, const Qubit& left,
                                    const Qubit& right, const Qubit& check)
{
    Instruction notLeft = InvertCircuit::Not(left),
                notRight = InvertCircuit::Not(right),
                notCheck = InvertCircuit::Not(check);
    // check = left ^ right: 1 when they differ
    if (mark == Qneq::cMark())
        return { ControlledNot(left, check), ControlledNot(right, check) };
    if (mark == Qeq::cMark())
        return { ControlledNot(left, check), ControlledNot(right, check),
                 notCheck };
    // check = !left & right: left < right
    if (mark == Qlt::cMark())
        return { notLeft, BinaryOpCircuit::Toffoli(left, right, check), notLeft };
    // check = left & !right: left > right
    if (mark == Qgt::cMark())
        return { notRight, BinaryOpCircuit::Toffoli(left, right, check), notRight };
    // left <= right is !(left > right)
    if (mark == Qle::cMark())
        return { notRight, BinaryOpCircuit::Toffoli(left, right, check), notRight,
                 notCheck };
    // left >= right is !(left < right)
    if (mark == Qge::cMark())
        return { notLeft, BinaryOpCircuit::Toffoli(left, right, check), notLeft,
                 notCheck };
    throw logic_error("Error @OperatorCircuit::Check: unknown relation '"
        + mark + "'");
}
// REVIEW_END

/**** Binary Operation Circuit ****/
Instruction BinaryOpCircuit::Toffoli(const Qubit& in0, const Qubit& in1, 
                                                            const Qubit& out)
{
    // i_0: -+-
    // i_1: -+-
    // o_0: -X-
    return Instruction("ccx", { in0, in1, out });
}

/**** Equal Operator Circuit ****/
EqCircuit::EqCircuit() 
{}

Instructions EqCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 2)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @EqCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    return { ControlledNot(arguments[0], arguments[1]) };
}

string EqCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing  = "\t  i_0: -+-";
        drawing += "\t  o_0: -X-";
    return drawing;
}

/**** Not-Equal Operator Circuit ****/
NeqCircuit::NeqCircuit() 
{
}

Instructions NeqCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 2)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @NeqCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    Instructions instructions = { ControlledNot(arguments[0], arguments[1]),
                                 InvertCircuit::Not(arguments[1]) };
    return instructions;
}

string NeqCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing  = "\t  i_0: -+---";
        drawing += "\t  o_0: -X-x-";
    return drawing;
}

/**** Less-Than Operator Circuit ****/
LtCircuit::LtCircuit()
{
}

Instructions LtCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 2)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @LtCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    Instructions instructions = { OperatorCircuit::Swap(arguments[0], 
                                                                arguments[1]),
                                  ResetCircuit::Reset(arguments[1]),
                                 InvertCircuit::Not(arguments[1]),
                                  ControlledNot(arguments[0], arguments[1]) };
    return instructions;
}

string LtCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing  = "\t i_0: -X-------+-";
        drawing += "\t o_0: -X-|0>-x-X-";
    return drawing;
};

/**** Less-Than-and-Equal Operator Circuit ****/
LeCircuit::LeCircuit() 
{
}

Instructions LeCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 2)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @LeCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    Instructions instructions = { OperatorCircuit::Swap(arguments[0],
                                                                arguments[1]),
                                  ControlledNot(arguments[0], arguments[1]) };
    return instructions;
}

string LeCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing  = "\t i_0: -X-+-";
        drawing += "\t o_0: -X-X-";
    return drawing;
}

/**** Greater-Than Operator Circuit ****/
GtCircuit::GtCircuit() 
{
}

Instructions GtCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 2)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @GtCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    Instructions instructions = { InvertCircuit::Not(arguments[1]),
                                  OperatorCircuit::Swap(arguments[0],
                                                                arguments[1]),
                                  ControlledNot(arguments[0], arguments[1]),
                                  ResetCircuit::Reset(arguments[1]) };
    return instructions;
}

string GtCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing = "\t  i_0: ---X-+----";
        drawing += "\t o_0: -x-X-X-|0>";
    return drawing;
}

/****  Greater-Than-and-Equal Operator Circuit ****/
GeCircuit::GeCircuit() 
{
}

Instructions GeCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 2)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @GeCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    Instructions instructions = { InvertCircuit::Not(arguments[1]),
                                  OperatorCircuit::Swap(arguments[0],
                                                                arguments[1]),
                                  ControlledNot(arguments[0], arguments[1]) };
    return instructions;
}
string GeCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing = "\t  i_0: ---X-+-";
        drawing += "\t o_0: -x-X-X-";
    return drawing;
}
/****  And Operation Circuit ****/
AndCircuit::AndCircuit() 
{
}

Instructions AndCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 3)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @AndCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    Instructions instructions = { Toffoli(arguments[0], arguments[1],
                                                                arguments[2]) };
    return instructions;
}

string AndCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing = "\t  i_0: -+-";
        drawing += "\t i_1: -+-";
        drawing += "\t o_0: -X-";
    return drawing;
}

/****  Not-And Operation Circuit ****/
NandCircuit::NandCircuit() 
{
}

Instructions NandCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 3)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @NandCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    Instructions instructions = { InvertCircuit::Not(arguments[2]),
                                  Toffoli(arguments[0], arguments[1],
                                                                arguments[2]) };
    return instructions;
}

string NandCircuit::draw() const
{
    string 
        drawing = "\t  i_0: ---+-";
        drawing += "\t i_1: ---+-";
        drawing += "\t o_0: -x-X-";
    return drawing;
}

/**** Or Operation Circuit ****/
OrCircuit::OrCircuit() 
{
}

Instructions OrCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 3)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @OrCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    QuReg aux(2, "_or_a_");
    Instructions instructions = { Toffoli(arguments[0], arguments[1], 
                                                                arguments[2]),
                OperatorCircuit::ControlledNot(arguments[0], arguments[2]),
                OperatorCircuit::ControlledNot(arguments[1], arguments[2]) };
    return instructions;
}

string OrCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing = "\t  i_0: -+-+---";
        drawing += "\t i_1: -+---+-";
        drawing += "\t o_0: -X-X-X-";
    return drawing;
}

/****  Not-Or Operation Circuit ****/
NorCircuit::NorCircuit() 
{
}

Instructions NorCircuit::create(const Qubits& arguments) const
{
    OrCircuit orCrct;
    Instructions instructions = orCrct.instructions(arguments);
    instructions += { InvertCircuit::Not(arguments[2]) };
    return instructions;
}

string NorCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing = "\t  i_0: -+-+-----";
        drawing += "\t i_1: -+---+---";
        drawing += "\t o_0: -X-X-X-x-";
    return drawing;
};

/**** Xor Operation Circuit ****/
XorCircuit::XorCircuit() 
{
}

Instructions XorCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() < 3)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @XorCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    Instructions instructions = { 
                OperatorCircuit::ControlledNot(arguments[0], arguments[2]),
                OperatorCircuit::ControlledNot(arguments[1], arguments[2]) };
    return instructions;
}

string XorCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing = "\t  i_0: -+---";
        drawing += "\t i_1: ---+-";
        drawing += "\t o_0: -X-X-";
    return drawing;
}

/****  Not-Xor Operation Circuit ****/
NxorCircuit::NxorCircuit() 
{
}

Instructions NxorCircuit::create(const Qubits& arguments) const
{
    XorCircuit xorCrct;
    Instructions instructions = xorCrct.instructions(arguments);
    instructions += { InvertCircuit::Not(arguments[2]) };
    return instructions;
}

string NxorCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing  = "\t i_0: -+-----";
        drawing += "\t i_1: ---+---";
        drawing += "\t o_0: -X-X-x-";
    return drawing;
}

/****  Half-Adder Operation Circuit ****/
HalfAdderCircuit::HalfAdderCircuit()
{
}

Instructions HalfAdderCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 4)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @HalfAdderCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    XorCircuit xorCrct;
    Instructions instructions = xorCrct.instructions({ arguments[0], arguments[1], arguments[2] });
    instructions += { BinaryOpCircuit::Toffoli(arguments[0], arguments[1], arguments[3]) };
    return instructions;
}

string HalfAdderCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing  = "\t i_0: -+---+-";
        drawing += "\t i_1: ---+-+-";
        drawing += "\t o_0: -X-X---";
        drawing += "\t c_0: -----X-";
    return drawing;
}

/****  Adder Operation Circuit ****/
// REVIEW: helper names restart with Qop::ResetIds (see AuxRegName())
//size_t AdderCircuit::gAuxCounter = 0;

string AdderCircuit::AuxRegName()
{
    // REVIEW_START: helper names restart with Qop::ResetIds
    // The static counter was never reset, so the names of the same circuit
    // depended on everything compiled before it; Qop::Id is restarted by
    // Qop::ResetIds, like the ids of operation outputs
    //string name = "_+" + to_string(gAuxCounter++);
    string name = "_+" + Qop::Id("adder circuit");
    // REVIEW_END
    return name;
}

AdderCircuit::AdderCircuit() 
{
    Qubits auxBits;
    string auxRegName = AuxRegName();
    QuReg aux(1, auxRegName + "_");
    auxBits.push_back(Qubit(aux, 0));
    aux.mName = auxRegName + "c0_";
    auxBits.push_back(Qubit(aux, 0));
    aux.mName = auxRegName + "c1_";
    auxBits.push_back(Qubit(aux, 0));
    QuOperandsMap& oprnds = operands();
    for (size_t count = 0; count < 3; count++)
    {
        QuantumBit qubit = auxBits[count];
        oprnds[qubit.mRegister.mName] = QuOperand(qubit, cSuperposition);
    }
}

Instructions AdderCircuit::create(const Qubits& arguments) const
{
    if (arguments.size() != 5)
        // REVIEW_START: error message with the arguments' size
        // Adding a number to a string literal moved the pointer into the text
        // instead of appending the number (-Wstring-plus-int)
        //throw logic_error(
        //    "Error @HadamardCircuit::instructions: arguments size is "
        //    + arguments.size());
        throw logic_error(
            "Error @AdderCircuit::instructions: arguments size is "
            + to_string(arguments.size()));
        // REVIEW_END
    
    Qubits auxs;
    for (auto auxPair : operands())
        auxs.push_back(auxPair.second.first);
    // half adder { out: a0 = i0 ^ i1; carry: a[1] = i[0] & i[1] }
    HalfAdderCircuit haCrct;
    Instructions instructions = 
                            haCrct.instructions({ arguments[0], arguments[1],
                                                    auxs[0], auxs[1] });
    // half adder { out: o0 = a0 ^ i2; carry: a[2] = a[0] & i[2] }
    instructions += haCrct.instructions({ auxs[0], arguments[2],
                                          arguments[3], auxs[2] });
    // c0 = a1 | a2
    OrCircuit orCrct;
    instructions += orCrct.instructions({ auxs[1], auxs[2], arguments[4] });
    return instructions;
}

string AdderCircuit::draw() const
{
    if (Circuit::operands().size() != 0)
        return Circuit::draw();
    string
        drawing  = "\t i_0: -+-----+-------------------";
        drawing += "\t i_1: ----+--+-------------------";
        drawing += "\t i_3: -------------+--+----------";
        drawing += "\t  _+: -X--X-----+-----+----------";
        drawing += "\t _c0: -------X-----------+--+----";
        drawing += "\t _c1: ----------------X--+-----+-";
        drawing += "\t o_0: ----------X--X-------------";
        drawing += "\t c_0: -------------------X--X--X-";
    return drawing;
}

/****  dann5 custom Circuit ****/
D5circuit::D5circuit()
    : Circuit()  
{
}

D5circuit::D5circuit(const D5circuit& right)
    :Circuit(right), mIns(right.mIns), mOuts(right.mOuts),
                    mInitOperands(right.mInitOperands),
    // REVIEW: a copy of an initialized (measured) circuit is initialized
    // (measured): initialize() and measure() don't add their instructions again
                    mInitialized(right.mInitialized), mMeasured(right.mMeasured),
    // REVIEW: comparisons with check bits
                    mChecks(right.mChecks), mHelpers(right.mHelpers)
{

}

void D5circuit::declare(const Qop& op)
{
    const Qdefs& ins = op.inputs();
    size_t numClbits = 0;
    for (auto pIn : ins)
    {
        QcellOp::Sp pOp = dynamic_pointer_cast<QcellOp>(pIn);
        if (pOp != nullptr)
            pIn = pOp->Qop::output();
        QuReg quReg(pIn->noqbs(), pIn->id());
        if(mIns.find(quReg.mName) == mIns.end())
        {
            mIns[quReg.mName] = quReg;
            numClbits += pIn->noqbs();
        }
    }

    const Qdefs& outs = op.outputs();
    for (auto pOut : outs)
    {
        QcellOp::Sp pOp = dynamic_pointer_cast<QcellOp>(pOut);
        if (pOp != nullptr)
            pOut = pOp->Qop::output();
        QuReg quReg(pOut->noqbs(), pOut->id());
        if (mOuts.find(quReg.mName) == mOuts.end())
        {
            mOuts[quReg.mName] = quReg;
            numClbits += pOut->noqbs();
        }
    }
}

QuantumBit D5circuit::input(const Qcell::Sp& pOperand)
{
    string id = pOperand->id();
    Qvalue value = pOperand->value();
    QuOperand quOperand;
    for (auto inReg : mIns)
    {
        if (id == inReg.first)
        {
            // quOperand.QuBit.QuantumRegister = outReg.QuantumRegister
            quOperand.first.first = inReg.second;
            // quOperand.QuBit.at = operands bit position
            quOperand.first.second = 0;
            // quOperand.Qvalue = value
            // REVIEW_START: unused variable
            // quOperand.second = pOperand->value();
            quOperand.second = value;
            // REVIEW_END
            break;
        }
    }
    QuReg quReg(quOperand.first.first);
    QuOperandsMap& oprnds = operands();
    if (oprnds.find(quReg.mName) == oprnds.end())
    {
        oprnds[quReg.mName] = quOperand;
        // only input operands are added to the list of initialization operands
        mInitOperands[quReg.mName] = quOperand;
    }
    return quOperand.first;
}

QuantumBit D5circuit::output(const Qcell::Sp& pOperand)
{
    string id = pOperand->id();
    Qvalue value = pOperand->value();
    QuOperand quOperand;
    for (auto outReg : mOuts)
    {
        if (id == outReg.first)
        {
            // quOperand.QuBit.QuantumRegister = outReg.QuantumRegister
            quOperand.first.first = outReg.second;
            // quOperand.QuBit.at = operands bit position
            quOperand.first.second = 0;
            // quOperand.Qvalue = value
            // REVIEW_START: unused variable
            // quOperand.second = pOperand->value();
            quOperand.second = value;
            // REVIEW_END
            break;
        }
    }
    QuReg quReg(quOperand.first.first);
    QuOperandsMap& oprnds= operands();
    if (oprnds.find(quReg.mName) == oprnds.end())
        oprnds[quReg.mName] = quOperand;
    return quOperand.first;
}

// REVIEW_START: comparisons with check bits
bool D5circuit::defined(const Qcell::Sp& pOperand) const
{
    if (pOperand->value() != cSuperposition) return true;
    return operands().find(pOperand->id()) != operands().end();
}

QuantumBit D5circuit::existing(const Qcell::Sp& pOperand)
{
    string id = pOperand->id();
    auto found = operands().find(id);
    if (found != operands().end())
        return found->second.first;
    // a known operand not yet in the circuit: a 1 gets an x gate
    QuReg quReg(1, id);
    mIns[id] = quReg;
    QuOperand quOperand(Qubit(quReg, 0), pOperand->value());
    operands()[id] = quOperand;
    mInitOperands[id] = quOperand;
    return quOperand.first;
}

QuantumBit D5circuit::free(const Qcell::Sp& pOperand)
{
    string id = pOperand->id();
    QuReg quReg(1, id);
    mIns[id] = quReg;
    QuOperand quOperand(Qubit(quReg, 0), cSuperposition);
    operands()[id] = quOperand;
    mInitOperands[id] = quOperand;
    return quOperand.first;
}

QuantumBit D5circuit::helper(const string& name)
{
    QuReg quReg(1, "?" + name + "#" + to_string(++mHelpers));
    mOuts[quReg.mName] = quReg;
    operands()[quReg.mName] = QuOperand(Qubit(quReg, 0), 0);
    return Qubit(quReg, 0);
}
// REVIEW_END

void D5circuit::initialize()
{
    if(!mInitialized)
    {
        Instructions initInstrcts;
        for (auto operand : mInitOperands)
            // if operand.Qvalue == cSuperposition
            if (operand.second.second == cSuperposition)
                initInstrcts.push_back(HadamardCircuit::Hadamard(operand.second.first));
        // if operand.Qvalue == 1
            else if (operand.second.second == 1)
                initInstrcts.push_back(InvertCircuit::Not(operand.second.first));
        Circuit::instructions() = initInstrcts + Circuit::instructions();
        mInitialized = true;
    }
}

void D5circuit::measure()
{
    if (!mMeasured)
    {
        ClReg clReg(operands().size(), "cl");
        size_t numClbits = 0;
        for (auto operand : operands())
        {
            if (numClbits == clReg.mNumClbits)
                throw logic_error("ERROR @D5circuit::measure: clReg["
                    + to_string(numClbits)
                    + "] is smaller than input QuRegs!");

            ClassicalBit clBit(clReg, numClbits);
            Instruction measure = MeasureCircuit::Measure(operand.second.first, clBit);
            Circuit::instructions().push_back(measure);
            numClbits++;
        }
        mMeasured = true;
    }
}

// REVIEW_START: circuit paging
size_t D5circuit::superposedNo() const
{
    size_t superposed = 0;
    for (auto operand : mInitOperands)
        if (operand.second.second == cSuperposition) superposed++;
    return superposed;
}

set<string> D5circuit::variables() const
{   // a register of one qubit is named by the dann5 Q cell it holds, e.g. x0
    // or _&4, and a register of more by that name and the qubit's position,
    // e.g. r[1], the way CircuitSolver names a measured qubit in a sample
    set<string> names;
    for (auto operand : operands())
    {
        const Qubit& qubit = operand.second.first;
        const string& name = qubit.first.second;
        if (IsHelper(name)) continue;
        if (qubit.first.first <= 1)
            names.insert(name);
        else
            names.insert(name + "[" + to_string(qubit.second) + "]");
    }
    return names;
}
// REVIEW_END

size_t D5circuit::nodesNo() const
{
    size_t noNodes = 0;
    for (auto in : mIns)
        noNodes += QuReg(in.second).mNumQubits;
    for (auto out : mOuts)
        noNodes += QuReg(out.second).mNumQubits;
    return noNodes;
}

Instructions D5circuit::create(const Qubits& arguments) const
{
    return Circuit::instructions();
}