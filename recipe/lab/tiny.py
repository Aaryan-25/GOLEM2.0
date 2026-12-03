# The Lab's tiny trainer: a small GPT learned from scratch, one letter at a time, written to be read.
# (Python only inside the Lab's room on the Asus, the Council 3 Dec.)
# Use: python tiny.py RUN-FOLDER          (settings in RUN-FOLDER/settings.txt, key=value lines)
#      python tiny.py RUN-FOLDER inspect "TEXT"   which next letters it considers after TEXT, and how sure
# Writes into the run folder: curve.csv (step, learning loss, testing loss), samples.txt (a sample every
# few steps), checkpoint.pt, results.txt. Same seed, same data, same settings -> the same result.
import math, os, sys, time
import torch, torch.nn as nn, torch.nn.functional as F

run = sys.argv[1]
S = {"data": "data.txt", "steps": "500", "batch": "16", "block": "64", "layers": "2", "heads": "2",
     "width": "64", "lr": "0.003", "seed": "1", "sample_every": "100", "test_share": "0.1", "dropout": "0.0"}
for line in open(os.path.join(run, "settings.txt")):
    if "=" in line and not line.startswith("#"):
        k, v = line.strip().split("=", 1); S[k] = v
torch.manual_seed(int(S["seed"])); torch.use_deterministic_algorithms(True, warn_only=True)
dev = "cuda" if torch.cuda.is_available() else "cpu"

text = open(os.path.join(run, S["data"]) if not os.path.isabs(S["data"]) else S["data"], encoding="utf-8").read()
letters = sorted(set(text)); stoi = {c: i for i, c in enumerate(letters)}          # how text is split: letters
data = torch.tensor([stoi[c] for c in text], dtype=torch.long)
cut = int(len(data) * (1 - float(S["test_share"]))); learn, test = data[:cut], data[cut:]
B, T, L, H, D = (int(S[k]) for k in ("batch", "block", "layers", "heads", "width"))

class Block(nn.Module):
    def __init__(s):
        super().__init__(); s.n1 = nn.LayerNorm(D); s.att = nn.MultiheadAttention(D, H, dropout=float(S["dropout"]), batch_first=True)
        s.n2 = nn.LayerNorm(D); s.ff = nn.Sequential(nn.Linear(D, 4 * D), nn.GELU(), nn.Linear(4 * D, D))
    def forward(s, x):
        m = torch.triu(torch.ones(x.size(1), x.size(1), device=x.device, dtype=torch.bool), 1)   # no peeking ahead
        a, w = s.att(s.n1(x), s.n1(x), s.n1(x), attn_mask=m, need_weights=True); s.last_attention = w
        x = x + a; return x + s.ff(s.n2(x))
class Tiny(nn.Module):
    def __init__(s):
        super().__init__(); s.tok = nn.Embedding(len(letters), D); s.pos = nn.Embedding(T, D)
        s.blocks = nn.ModuleList(Block() for _ in range(L)); s.out = nn.Linear(D, len(letters))
    def forward(s, idx):
        x = s.tok(idx) + s.pos(torch.arange(idx.size(1), device=idx.device))
        for b in s.blocks: x = b(x)
        return s.out(x)

model = Tiny().to(dev)
ck = os.path.join(run, "checkpoint.pt")

def batch(src, g):
    i = torch.randint(len(src) - T - 1, (B,), generator=g)
    return torch.stack([src[j:j + T] for j in i]).to(dev), torch.stack([src[j + 1:j + T + 1] for j in i]).to(dev)

def write(prompt="\n", n=200, temp=1.0, g=None):
    model.eval(); idx = torch.tensor([[stoi.get(c, 0) for c in prompt]], device=dev)
    with torch.no_grad():
        for _ in range(n):
            p = F.softmax(model(idx[:, -T:])[0, -1] / temp, -1)
            idx = torch.cat([idx, torch.multinomial(p, 1, generator=g).view(1, 1)], 1)
    model.train(); return "".join(letters[i] for i in idx[0].tolist())

if len(sys.argv) > 2 and sys.argv[2] == "say":           # it carries on from my text
    model.load_state_dict(torch.load(ck, map_location=dev)); model.eval()
    s = sys.argv[3] if len(sys.argv) > 3 else "\n"
    idx = torch.tensor([[stoi.get(c, 0) for c in s[-T:]]], device=dev); g = torch.Generator(device="cpu").manual_seed(1)
    with torch.no_grad():
        for _ in range(120):
            p = F.softmax(model(idx[:, -T:])[0, -1] / 0.8, -1).cpu(); idx = torch.cat([idx, torch.multinomial(p, 1, generator=g).view(1, 1).to(dev)], 1)
    print("".join(letters[i] for i in idx[0, len(s[-T:]):].tolist())); sys.exit(0)

if len(sys.argv) > 2 and sys.argv[2] == "inspect":       # inside the brain
    model.load_state_dict(torch.load(ck, map_location=dev)); model.eval()
    s = sys.argv[3] if len(sys.argv) > 3 else "\n"
    idx = torch.tensor([[stoi.get(c, 0) for c in s[-T:]]], device=dev)
    with torch.no_grad(): p = F.softmax(model(idx)[0, -1], -1)
    print("How the text is split: one piece per letter (%d different letters)." % len(letters))
    print("After %r it considered:" % s[-20:])
    for v, i in zip(*torch.topk(p, min(5, len(letters)))): print("  %r  %.1f%% sure" % (letters[i], 100 * v.item()))
    w = model.blocks[-1].last_attention[0, -1]
    print("It looked most at: " + ", ".join("%r (%.0f%%)" % (s[-T:][j], 100 * w[j].item()) for j in torch.topk(w, min(3, len(w)))[1].tolist()))
    sys.exit(0)

opt = torch.optim.AdamW(model.parameters(), lr=float(S["lr"]))
g = torch.Generator().manual_seed(int(S["seed"]))
start = time.time(); steps = int(S["steps"]); every = int(S["sample_every"])
with open(os.path.join(run, "curve.csv"), "w") as curve, open(os.path.join(run, "samples.txt"), "w") as samples:
    curve.write("step,learning_loss,testing_loss\n")
    for step in range(1, steps + 1):
        x, y = batch(learn, g); loss = F.cross_entropy(model(x).view(-1, len(letters)), y.view(-1))
        opt.zero_grad(); loss.backward(); opt.step()
        if step % max(1, steps // 20) == 0 or step == steps:
            with torch.no_grad():
                tx, ty = batch(test if len(test) > T + 2 else learn, torch.Generator().manual_seed(step))
                tl = F.cross_entropy(model(tx).view(-1, len(letters)), ty.view(-1)).item()
            curve.write("%d,%.4f,%.4f\n" % (step, loss.item(), tl)); curve.flush()
            print("step %d: learning %.3f, testing %.3f" % (step, loss.item(), tl), flush=True)
        if step % every == 0 or step == steps:
            samples.write("== step %d ==\n%s\n" % (step, write(g=torch.Generator().manual_seed(step)))); samples.flush()
torch.save(model.state_dict(), ck)
with open(os.path.join(run, "results.txt"), "w") as r:
    r.write("final_learning_loss=%.4f\nfinal_testing_loss=%.4f\nseconds=%.0f\nparameters=%d\ndevice=%s\n" %
            (loss.item(), tl, time.time() - start, sum(p.numel() for p in model.parameters()), dev))
print("done: learning %.4f, testing %.4f" % (loss.item(), tl))
