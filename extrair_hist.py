import xml.etree.ElementTree as ET
import sys

if len(sys.argv) < 3:
    print("Uso: python3 extrai_hist.py <arquivo.xml> <sufixo>")
    sys.exit(1)

xml_file = sys.argv[1]
sufixo = sys.argv[2]

tree = ET.parse(xml_file)
root = tree.getroot()

for flow in root.iter("Flow"):
    flow_id = flow.get("flowId")

    for hist_name, out_suffix in [
        ("delayHistogram", "delay"),
        ("jitterHistogram", "jitter")
    ]:

        hist = flow.find(hist_name)

        if hist is None:
            continue

        filename = "flow{}_{}_{}.dat".format(
            flow_id,
            out_suffix,
            sufixo
        )

        with open(filename, "w") as f:
            for b in hist.findall("bin"):
                start = float(b.get("start"))
                width = float(b.get("width"))
                count = int(b.get("count"))

                centro = start + width / 2

                f.write("{} {}\n".format(centro, count))

        print("gerado: {}".format(filename))
