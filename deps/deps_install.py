import os
import shutil

git_packages = [
    # git_url, folder_name, cmake_options[optional], git_ref[optional]
    ["https://github.com/nlohmann/json.git", "nlohmann", "-DJSON_BuildTests=OFF"],
    ["https://github.com/3173936816/lcy.git", "lcy", "-DLCY_BUILD_TESTS=OFF"],
    ["https://github.com/gabime/spdlog.git", "spdlog", "-DSPDLOG_BUILD_TESTS=OFF -DSPDLOG_BUILD_EXAMPLE=OFF"],
    ["https://github.com/mariusbancila/croncpp.git", "croncpp", ""],
    ["https://github.com/kainjow/Mustache.git", "mustache", ""],
    ["https://github.com/uriparser/uriparser.git", "uriparser", "-DURIPARSER_BUILD_DOCS=OFF -DURIPARSER_BUILD_TESTS=OFF -DURIPARSER_BUILD_TOOLS=OFF"],
    ["https://github.com/pboettch/json-schema-validator.git", "json-schema-validator", "-DJSON_VALIDATOR_BUILD_TESTS=OFF -DJSON_VALIDATOR_BUILD_EXAMPLES=OFF"],
    ["https://github.com/curl/curl.git", "curl", "-DBUILD_SHARED_LIBS=OFF -DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF -DCURL_USE_OPENSSL=ON -DCURL_USE_LIBPSL=OFF -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_LIBIDN2=OFF -DCURL_USE_LIBSSH2=OFF", "curl-8_24_0"],
    ["https://github.com/mariadb-corporation/mariadb-connector-c.git", "mariadb-connector-c", "-DCMAKE_BUILD_TYPE=Release -DWITH_SSL=OPENSSL -DWITH_CURL=OFF -DWITH_UNIT_TESTS=OFF"]
]


def lib_already_in_sys(lib_dir):
    for one_sys_include_dir in ("/usr/include", "/usr/local/include"):
        if os.path.exists("{0}/{1}".format(one_sys_include_dir, lib_dir)):
            return True
    return False


if __name__ == "__main__":
    os.makedirs("sources", exist_ok=True)
    os.makedirs("builds", exist_ok=True)
    os.makedirs("packages", exist_ok=True)

    for one_package_info in git_packages:
        if lib_already_in_sys(one_package_info[1]):
            continue

        if not os.path.exists("./sources/{0}".format(one_package_info[1])):
            os.system("git clone {0} ./sources/{1}".format(
                one_package_info[0], one_package_info[1]))

        cmake_build_flags = ""
        if len(one_package_info) > 2:
            cmake_build_flags = one_package_info[2]

        os.makedirs("./builds/{0}".format(one_package_info[1]), exist_ok=True)
        os.system(
            "cmake ./sources/{0} -B ./builds/{0} "
            "-DCMAKE_PREFIX_PATH=./packages "
            "-DCMAKE_INSTALL_PREFIX=./packages {1}".format(
                one_package_info[1], cmake_build_flags))
        os.system(
            "cmake --build ./builds/{0} --parallel 8 --target install".format(one_package_info[1]))