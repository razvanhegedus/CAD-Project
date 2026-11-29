simple Source
{
    parameters:
        double sendIaTime @unit(ms) = default(10ms); // fallback if useLoadFormula == false
        bool useLoadFormula = default(true);
        @display("i=block/source");

    gates:
        output txPackets;
}