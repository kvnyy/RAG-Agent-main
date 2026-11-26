import hashlib
import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CORPUS = ROOT / "data" / "legal_corpus"


def read_jsonl(path: Path) -> list[dict]:
    return [
        json.loads(line)
        for line in path.read_text(encoding="utf-8").splitlines()
        if line.strip()
    ]


class LegalCorpusTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.laws = read_jsonl(CORPUS / "01_laws" / "index.jsonl")
        cls.articles = read_jsonl(CORPUS / "01_laws" / "articles.jsonl")
        cls.contracts = read_jsonl(CORPUS / "02_contract_templates" / "index.jsonl")
        cls.benchmarks = read_jsonl(
            CORPUS / "02_contract_templates" / "benchmark_samples.jsonl"
        )
        cls.cases = [
            row
            for path in sorted((CORPUS / "03_cases").glob("official_cases*.jsonl"))
            for row in read_jsonl(path)
        ]
        cls.qa = [
            row
            for path in sorted((CORPUS / "04_qa").glob("seed_qa*.jsonl"))
            for row in read_jsonl(path)
        ]
        cls.conflicts = [
            row
            for path in sorted(
                (CORPUS / "05_conflicts").glob("seed_conflicts*.jsonl")
            )
            for row in read_jsonl(path)
        ]
        cls.laws_by_id = {law["id"]: law for law in cls.laws}
        cls.articles_by_key = {
            (article["law_id"], article["article"]): article
            for article in cls.articles
        }

    def test_all_jsonl_files_parse(self):
        for path in CORPUS.rglob("*.jsonl"):
            with self.subTest(path=path):
                self.assertGreater(len(read_jsonl(path)), 0)

    def test_ids_are_unique_in_each_dataset(self):
        for path in CORPUS.rglob("*.jsonl"):
            rows = read_jsonl(path)
            ids = [row["id"] for row in rows]
            with self.subTest(path=path):
                self.assertEqual(len(ids), len(set(ids)))

    def test_law_artifacts_and_hashes(self):
        self.assertEqual(len(self.laws), 16)
        for law in self.laws:
            with self.subTest(law=law["id"]):
                raw_path = ROOT / law["raw_file"]
                text_path = ROOT / law["text_file"]
                self.assertTrue(raw_path.is_file())
                self.assertTrue(text_path.is_file())
                digest = hashlib.sha256(raw_path.read_bytes()).hexdigest()
                self.assertEqual(digest, law["sha256"])
                self.assertGreater(len(text_path.read_text(encoding="utf-8")), 1000)

    def test_article_index_is_unique_and_source_linked(self):
        self.assertEqual(len(self.articles), 1820)
        self.assertEqual(len(self.articles_by_key), len(self.articles))
        for article in self.articles:
            with self.subTest(article=article["id"]):
                self.assertTrue(article["text"].startswith(article["article"]))
                self.assertEqual(article["char_count"], len(article["text"]))
                self.assertIn(article["law_id"], self.laws_by_id)
                digest = hashlib.sha256(
                    article["text"].encode("utf-8")
                ).hexdigest()
                self.assertEqual(digest, article["text_sha256"])

    def test_contract_artifacts_and_hashes(self):
        self.assertEqual(len(self.contracts), 17)
        for contract in self.contracts:
            with self.subTest(contract=contract["id"]):
                raw_path = ROOT / contract["raw_file"]
                self.assertTrue(raw_path.is_file())
                digest = hashlib.sha256(raw_path.read_bytes()).hexdigest()
                self.assertEqual(digest, contract["sha256"])

    def test_benchmark_file_paths_exist(self):
        for benchmark in self.benchmarks:
            with self.subTest(benchmark=benchmark["id"]):
                self.assertTrue((ROOT / benchmark["file"]).is_file())

    def test_all_legal_basis_references_resolve(self):
        rows = self.cases + self.qa + self.conflicts
        for row in rows:
            for basis in row.get("legal_basis", []):
                with self.subTest(record=row["id"], basis=basis):
                    law = self.laws_by_id.get(basis["law_id"])
                    self.assertIsNotNone(law, f"未知法规 ID: {basis['law_id']}")
                    key = (basis["law_id"], basis["article"])
                    self.assertIn(
                        key,
                        self.articles_by_key,
                        f"{law['title']} 未找到条文索引 {basis['article']}",
                    )


if __name__ == "__main__":
    unittest.main()
