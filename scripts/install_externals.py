#!/usr/bin/env python3
import subprocess
import yaml
import os
import multiprocessing
# import sys  # 더 이상 필요하지 않음

jobs = multiprocessing.cpu_count()

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_ROOT = os.path.abspath(os.path.join(SCRIPT_DIR, ".."))

def run(cmd, cwd=None):
    print(f"[RUN] {' '.join(cmd)}")
    subprocess.run(cmd, cwd=cwd, check=True)

def build_and_install(lib, is_emscripten=False):
    # 이 함수는 이전과 동일하게 유지합니다.
    name = lib["name"]
    path = os.path.join(PROJECT_ROOT, lib["path"])
    build_types = lib.get("build_types", ["Release"])

    # Emscripten 빌드 여부에 따라 설정 분기
    if is_emscripten:
        # Emscripten 전용 키를 우선 사용, 없으면 기본값 사용
        options = lib.get("emscripten_cmake_options", lib.get("cmake_options", []))
        # Emscripten 전용 설치 경로 키가 없으면, 기본 경로에 _em 접미사 추가
        prefix_key = lib.get("emscripten_install_prefix", lib["install_prefix"] + "_em")
        build_suffix = "_em"  # 빌드 디렉터리 접미사
        cmake_exe = "emcmake cmake" # 사용할 명령어
    else:
        # 네이티브 빌드
        options = lib.get("cmake_options", [])
        prefix_key = lib["install_prefix"]
        build_suffix = ""
        cmake_exe = "cmake"

    base_install_prefix = os.path.join(PROJECT_ROOT, prefix_key)

    for build_type in build_types:
        build_type_lc = build_type.lower()
        install_prefix = os.path.join(base_install_prefix, build_type_lc)
        
        # 빌드 디렉터리 이름에 접미사 추가 (e.g., build_debug_em)
        build_dir = os.path.join(path, f"build_{build_type_lc}{build_suffix}")

        build_name = f"{name} ({build_type}{build_suffix})"
        print(f"\n===== Installing {build_name} =====")
        if is_emscripten:
            cmake_cmd = [
                "emcmake",
                "cmake",
                f"-S{path}",
                f"-B{build_dir}",
                f"-DCMAKE_BUILD_TYPE={build_type}",
                f"-DCMAKE_INSTALL_PREFIX={install_prefix}",
            ] + options
        else:
            cmake_cmd = [
                "cmake",
                f"-S{path}",
                f"-B{build_dir}",
                f"-DCMAKE_BUILD_TYPE={build_type}",
                f"-DCMAKE_INSTALL_PREFIX={install_prefix}",
            ] + options

        run(cmake_cmd)

        # 2) build
        run(["cmake", "--build", build_dir, "--config", build_type, f"--parallel", str(jobs)])

        # 3) install
        run(["cmake", "--install", build_dir, "--config", build_type])

def main():
    # --- 플래그 파싱 로직 제거 ---
    
    config_path = os.path.join(SCRIPT_DIR, "config.yaml")
    with open(config_path) as f:
        config = yaml.safe_load(f)

    for lib in config["libraries"]:
        # 1. 항상 네이티브 빌드를 먼저 실행
        print(f"\n--- Building Native: {lib['name']} ---")
        build_and_install(lib, is_emscripten=False)

        # 2. Emscripten 설정이 있는지 확인
        # (emscripten_install_prefix 또는 emscripten_cmake_options 키가 있는지)
        has_emscripten_config = "emscripten_install_prefix" in lib or \
                                "emscripten_cmake_options" in lib

        if has_emscripten_config:
            # 3. 설정이 있다면 Emscripten 빌드도 실행
            print(f"\n--- Building Emscripten: {lib['name']} ---")
            build_and_install(lib, is_emscripten=True)

if __name__ == "__main__":
    main()