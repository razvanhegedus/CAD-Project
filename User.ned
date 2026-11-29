import MyQ;
import Source;

module User
{
    parameters:
        int weight = default(1);          // W[i]: e.g., 6 (HP), 2 (MP), 1 (LP)
        double linkQuality = default(1.0); // r[i]: channel quality metric for OS / PF
        @display("i=block/user");

    gates:
        output txPackets;
        output txInfo;
        input rxScheduling;

    submodules:
        generator: Source {
            @display("p=60,60");
        }
        myqq: MyQ {
            @display("p=60,150");
        }

    connections:
        rxScheduling --> myqq.rxScheduling;
        generator.txPackets --> myqq.rxPackets;
        myqq.txPackets --> txPackets;
        myqq.txInfo --> txInfo;
}