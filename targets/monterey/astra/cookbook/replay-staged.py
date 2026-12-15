#!/usr/bin/env python3
"""Reproduce the eleven recorded source objects without old laboratory inputs."""
from pathlib import Path
import struct
import argparse, concurrent.futures, hashlib, json, os, shlex, shutil, subprocess

def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()

def relative(path):
    p = Path(path)
    if p.is_absolute():
        p = p.relative_to("/workspace")
    p = Path(os.path.normpath(p))
    if p.is_absolute() or ".." in p.parts:
        raise ValueError(path)
    return p

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--vanilla", type=Path, required=True)
    parser.add_argument("--compiler-bin", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--jobs", type=int, default=1, choices=(1, 2, 3))
    parser.add_argument("--recipe", default="STAGED-RECIPE-11.json", choices=("STAGED-RECIPE-11.json", "STAGED-RECIPE-BATCH.json", "STAGED-RECIPE-HISTORICAL.json", "STAGED-RECIPE-PLANS.json", "STAGED-RECIPE-ACTIVE.json", "STAGED-RECIPE-SPECIAL.json"))
    parser.add_argument("--indices", nargs="+", type=int)
    parser.add_argument("--input-map", type=Path)
    args = parser.parse_args()
    cookbook = Path(__file__).resolve().parent
    vanilla = args.vanilla.resolve()
    bin_dir = args.compiler_bin.resolve()
    output = args.output.absolute()
    manifest = json.loads((cookbook / "BUILD-DEPENDENCIES.json").read_text())
    recipe = json.loads((cookbook / args.recipe).read_text())
    routed = {v["index"]: v for v in json.loads(args.input_map.read_text())["records"]} if args.input_map else {}
    assert subprocess.check_output(["git", "-C", str(vanilla), "rev-parse", "HEAD"], text=True).strip() == "27b03b360a988dfd3dfdf34262bb0042026747cc"
    for name in ("clang", "clang++"):
        assert digest(bin_dir / name) == recipe["compiler_sha256"]
    units = {u["index"]: u for u in manifest["observed_command_units"]}
    selected = recipe["units"]
    if args.indices is not None:
        selected = [u for u in selected if u["index"] in args.indices]
        assert {u["index"] for u in selected} == set(args.indices)
    assert selected
    output.mkdir(parents=True, exist_ok=False)

    def build(record):
        i = record["index"]
        if "dependency_indices" in record:
            u = dict(object_sha256=record["expected"], cwd=record["cwd"], observed_dependencies=record["dependency_indices"], command=record["command"])
        else:
            u = units[i]
        assert record["expected"] == u["object_sha256"] and record["cwd"] == u["cwd"]
        work = output / str(i)
        stage = work / "tree"
        stage.mkdir(parents=True)
        paths = {}
        order = []
        for k in u["observed_dependencies"]:
            v = manifest["files"][k]
            p = relative(v["path"])
            order.append(str(p))
            if p in paths:
                assert paths[p] == v["sha256"]
                continue
            if args.input_map:
                assert routed[k]["sha256"] == v["sha256"]
                src = Path(routed[k]["path"])
            elif v["storage"] == "pinned_vanilla":
                src = vanilla / relative(v["vanilla_path"])
            elif v["storage"] == "private_copy":
                src = cookbook / relative(v["copy"])
            else:
                raise ValueError(v["storage"])
            assert digest(src) == v["sha256"]
            dst = stage / p
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, dst)
            paths[p] = v["sha256"]
        for group in record["alias_groups"]:
            names = list(dict.fromkeys(relative(name) for name in group))
            ref = stage / names[0]
            for name in names[1:]:
                dst = stage / name
                assert digest(dst) == digest(ref)
                dst.unlink()
                dst.hardlink_to(ref)
        cwd = stage / relative(u["cwd"])
        cwd.mkdir(parents=True, exist_ok=True)
        command = u["command"].copy()
        command[0] = str(bin_dir / Path(command[0]).name)
        obj, dep = work / "object.o", work / "object.d"
        for k in range(1, len(command)):
            t = command[k]
            if t.startswith("-I/workspace/"):
                # Validate containment, but preserve original argument spelling:
                # clang records lexical include paths in DWARF.
                checked = relative(t[2:])
                (stage / checked).mkdir(parents=True, exist_ok=True)
                command[k] = "-I" + str(stage) + t[2:][len("/workspace"):]
            elif t.startswith(("-ffile-prefix-map=/workspace/", "-fdebug-prefix-map=/workspace/")):
                option, source, target = t.split("=", 2)
                relative(source)
                command[k] = option + "=" + str(stage) + source[len("/workspace"):] + "=" + target
            elif t.startswith("/workspace/"):
                relative(t)
                command[k] = str(stage) + t[len("/workspace"):]
                if k > 0 and command[k-1] in ("-iquote", "-isystem", "-I"):
                    Path(command[k]).mkdir(parents=True, exist_ok=True)
        command[command.index("-o")+1] = str(obj)
        command[command.index("-MF")+1] = str(dep)
        command.insert(1, "-ffile-prefix-map=" + str(stage) + "=/workspace")
        c = subprocess.run(command, cwd=cwd, capture_output=True, timeout=60)
        (work / "compile.stderr").write_bytes(c.stderr)
        (work / "compile.stdout").write_bytes(c.stdout)
        actual_order = []
        outside = []
        if dep.is_file():
            for token in shlex.split(dep.read_text().replace("\\\n", " ").splitlines()[0].split(":", 1)[1]):
                p = Path(os.path.normpath(str(cwd / Path(token))))
                if p.is_relative_to(stage):
                    actual_order.append(str(p.relative_to(stage)))
                else:
                    outside.append(str(p))
        raw_sha256 = digest(obj) if obj.is_file() else None
        transform = record.get("post_compile")
        if c.returncode == 0 and transform is not None:
            assert transform["kind"] == "historical_macho_section_segment_names"
            assert raw_sha256 == transform["raw_sha256"]
            raw = obj.read_bytes()
            assert struct.unpack_from("<II", raw) == (0xfeedfacf, 0x1000007)
            assert struct.unpack_from("<I", raw, 12)[0] == 1
            sections = {}
            offset = 32
            for _ in range(struct.unpack_from("<I", raw, 16)[0]):
                cmd, size = struct.unpack_from("<II", raw, offset)
                assert size >= 8 and offset + size <= len(raw)
                if cmd == 0x19:
                    for k in range(struct.unpack_from("<I", raw, offset + 64)[0]):
                        pos = offset + 72 + 80*k
                        assert pos + 80 <= offset + size
                        section, segment = struct.unpack_from("<16s16s", raw, pos)
                        sections[pos+16] = (section.rstrip(b"\0").decode(), segment.rstrip(b"\0").decode(), struct.unpack_from("<I", raw, pos+64)[0])
                offset += size
            data = bytearray(raw)
            for edit in transform["edits"]:
                pos = edit["offset"]
                assert sections[pos] == (edit["section"], edit["old"], edit["flags"])
                name = edit["new"].encode()
                assert len(name) <= 16
                data[pos:pos+16] = name.ljust(16, b"\0")
            assert hashlib.sha256(data).hexdigest() == record["expected"]
            (work / "object.raw.o").write_bytes(raw)
            obj.write_bytes(data)
        actual = digest(obj) if obj.is_file() else None
        result = dict(index=i, expected=record["expected"], actual=actual,
                      exit=c.returncode, dependency_order_equal=actual_order == order and not outside,
                      outside_dependencies=outside, input_count=len(paths), argv=command, cwd=str(cwd),
                      raw_sha256=raw_sha256, post_compile=transform)
        result["status"] = "PASS_SCOPED_STAGED_COMPILE" if c.returncode == 0 and actual == record["expected"] and result["dependency_order_equal"] else "HOLD"
        (work / "RESULT.json").write_text(json.dumps(result, indent=2)+"\n")
        print(i, result["status"], flush=True)
        return result

    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        results = list(pool.map(build, selected))
    (output / "RESULT.json").write_text(json.dumps(results, indent=2)+"\n")
    return 0 if all(r["status"] == "PASS_SCOPED_STAGED_COMPILE" for r in results) else 1

if __name__ == "__main__":
    raise SystemExit(main())
